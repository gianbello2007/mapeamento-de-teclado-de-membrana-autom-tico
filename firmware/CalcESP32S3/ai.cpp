#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include <atomic>
#include "ai.h"
#include "config_store.h"
#include "ca_bundle.h"

namespace ai {

static const int MAX_TURNS = 6;               // conversa cheia => recomeca (ver addTurn)
static const uint32_t HTTP_TIMEOUT_MS = 180000;

static const char* SYSTEM_PROMPT =
  "Voce e um assistente de matematica e estudos dentro de uma calculadora. "
  "A tela tem so 31 colunas por 5 linhas e nao mostra acentos nem formatacao. "
  "Responda em portugues do Brasil, de forma curta e direta. "
  "Use somente texto simples: sem markdown, sem LaTeX, sem tabelas, sem emojis. "
  "Escreva matematica em linha, por exemplo x^2, sqrt(x), pi, (a+b)/c, integral de 0 a 1 de x^2 dx. "
  "Em contas e exercicios, mostre os passos principais numerados (1), 2), ...) e termine com uma "
  "linha 'R: <resultado final>'.";

static volatile State st = IDLE;
static volatile bool cancelled = false, offWhenDone = false, withHist = true;
static std::atomic<uint32_t> doneSeq{0};
static std::string lastText;
static uint32_t t0 = 0;
static std::string pendingUser, errMsg;
static std::vector<Turn> hist;
static TaskHandle_t task = nullptr;

State state() { return st; }
uint32_t elapsedMs() { return millis() - t0; }
const std::string& error() { return errMsg; }
const std::vector<Turn>& history() { return hist; }
bool busy() { return st == CONNECTING || st == SENDING || task != nullptr; }
uint32_t seq() { return doneSeq.load(); }
const std::string& lastAnswer() { return lastText; }
const std::string& pending() { return pendingUser; }
void cancel() { if (busy()) cancelled = true; }
void clearHistory() { if (!busy()) hist.clear(); }

const char* configProblem() {
  if (cfg::c.ssid.length() == 0) return "Wi-Fi nao configurado";
  if (cfg::c.key.length() == 0) return "Chave da IA nao configurada";
  return nullptr;
}

bool wifiConnected() { return WiFi.status() == WL_CONNECTED; }

bool wifiConnectBlocking(uint32_t timeoutMs) {
  if (wifiConnected()) return true;
  if (cfg::c.ssid.length() == 0) return false;
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(true);
  WiFi.begin(cfg::c.ssid.c_str(), cfg::c.pass.c_str());
  uint32_t t = millis();
  while (millis() - t < timeoutMs) {
    if (WiFi.status() == WL_CONNECTED) return true;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  return false;
}

void wifiOff() {
  if (busy()) return;
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
}

void shutdown() {
  if (busy()) { cancelled = true; offWhenDone = true; }
  else wifiOff();
}

// ------------------------------------------------------------------
//  HTTPS POST manual (controle total do tempo de espera; aceita chunked)
// ------------------------------------------------------------------
static bool readLine(WiFiClientSecure& c, String& line, uint32_t deadline) {
  line = "";
  while ((int32_t)(deadline - millis()) > 0) {
    if (cancelled) return false;
    while (c.available()) {
      char ch = (char)c.read();
      if (ch == '\n') { line.trim(); return true; }
      if (line.length() < 2048) line += ch;
    }
    if (!c.connected() && !c.available()) return line.length() > 0;
    vTaskDelay(pdMS_TO_TICKS(5));
  }
  return false;
}

static bool readBytes(WiFiClientSecure& c, String& out, size_t n, uint32_t deadline, size_t limit) {
  char buf[512];
  while (n > 0 && (int32_t)(deadline - millis()) > 0) {
    if (cancelled) return false;
    int a = c.available();
    if (a <= 0) {
      if (!c.connected()) return false;
      vTaskDelay(pdMS_TO_TICKS(5));
      continue;
    }
    size_t want = n < sizeof(buf) ? n : sizeof(buf);
    if ((size_t)a < want) want = a;
    int r = c.read((uint8_t*)buf, want);
    if (r <= 0) continue;
    if (out.length() + r > limit) return false;
    out.concat(buf, r);
    n -= r;
  }
  return n == 0;
}

static int httpsPost(const String& url, const String& extraHeaders, const String& body, String& resp) {
  // separa https://host/caminho
  if (!url.startsWith("https://")) { errMsg = "URL precisa comecar com https://"; return -1; }
  int slash = url.indexOf('/', 8);
  String host = slash < 0 ? url.substring(8) : url.substring(8, slash);
  String path = slash < 0 ? "/" : url.substring(slash);

  WiFiClientSecure cli;
  if (cfg::c.insecureTls) cli.setInsecure(); else cli.setCACert(CA_BUNDLE);
  cli.setHandshakeTimeout(30);
  if (!cli.connect(host.c_str(), 443)) {
    char e[96] = {0};
    cli.lastError(e, sizeof e);
    errMsg = std::string("Falha ao conectar em ") + host.c_str() + ": " + e;
    return -1;
  }
  String req = "POST " + path + " HTTP/1.1\r\nHost: " + host + "\r\n" + extraHeaders +
               "Content-Type: application/json\r\nAccept: application/json\r\n"
               "User-Agent: CalcESP32S3\r\nContent-Length: " + String(body.length()) +
               "\r\nConnection: close\r\n\r\n";
  cli.print(req);
  const char* p = body.c_str(); size_t left = body.length();
  while (left) { size_t n = cli.write((const uint8_t*)p, left > 1024 ? 1024 : left); if (!n) break; p += n; left -= n; }
  if (left) { errMsg = "Falha ao enviar a pergunta"; return -1; }

  uint32_t deadline = millis() + HTTP_TIMEOUT_MS;
  String line;
  if (!readLine(cli, line, deadline)) { errMsg = cancelled ? "Cancelado" : "Sem resposta do servidor (tempo esgotado)"; return -1; }
  int status = 0;
  int sp = line.indexOf(' ');
  if (sp > 0) status = line.substring(sp + 1).toInt();
  long contentLen = -1; bool chunked = false;
  while (readLine(cli, line, deadline) && line.length()) {
    String l = line; l.toLowerCase();
    if (l.startsWith("content-length:")) contentLen = l.substring(15).toInt();
    if (l.startsWith("transfer-encoding:") && l.indexOf("chunked") > 0) chunked = true;
  }
  const size_t LIMIT = 96 * 1024;
  resp = "";
  if (chunked) {
    while (true) {
      if (!readLine(cli, line, deadline)) break;
      long n = strtol(line.c_str(), nullptr, 16);
      if (n <= 0) break;
      if (!readBytes(cli, resp, n, deadline, LIMIT)) break;
      readLine(cli, line, deadline);   // CRLF depois do bloco
    }
  } else if (contentLen >= 0) {
    readBytes(cli, resp, contentLen, deadline, LIMIT);
  } else {
    while (cli.connected() || cli.available()) {
      if (!readBytes(cli, resp, 1, deadline, LIMIT)) break;
    }
  }
  cli.stop();
  if (cancelled) { errMsg = "Cancelado"; return -1; }
  return status;
}

static std::string httpErrorText(int status, JsonDocument& doc) {
  const char* m = doc["error"]["message"] | (const char*)nullptr;
  if (!m) m = doc[0]["error"]["message"] | (const char*)nullptr;  // formato do Gemini
  std::string base;
  switch (status) {
    case 400: base = "Pedido invalido (400)"; break;
    case 401: base = "Chave da IA invalida (401)"; break;
    case 403: base = "Sem permissao (403)"; break;
    case 404: base = "Modelo ou URL nao encontrado (404)"; break;
    case 413: base = "Conversa grande demais (413)"; break;
    case 429: base = "Limite de uso ou creditos esgotados (429)"; break;
    case 500: case 502: case 503: case 529: base = "Servidor da IA ocupado, tente de novo"; break;
    default: base = "Erro HTTP " + std::to_string(status);
  }
  if (m) base += ": " + std::string(m);
  return base;
}

static bool claudeFallbackModel(const String& m) {
  return m == "claude-opus-5-5" || m == "claude-opus-5" || m == "claude-sonnet-5-5" ||
         m == "claude-fable-5-2" || m == "claude-fable-5-1";
}

static bool askClaude(Turn& out) {
  JsonDocument req;
  req["model"] = cfg::c.model;
  req["max_tokens"] = 16000;
  req["system"] = SYSTEM_PROMPT;
  if (cfg::c.effort.length()) req["output_config"]["effort"] = cfg::c.effort;
  bool fb = claudeFallbackModel(cfg::c.model);
  if (fb) req["fallbacks"] = "default";
  JsonArray msgs = req["messages"].to<JsonArray>();
  if (withHist) for (auto& t : hist) {
    JsonObject u = msgs.add<JsonObject>(); u["role"] = "user"; u["content"] = t.user;
    JsonObject a = msgs.add<JsonObject>(); a["role"] = "assistant";
    a["content"] = serialized(t.raw.c_str(), t.raw.size());   // conteudo original, sem alterar
  }
  JsonObject u = msgs.add<JsonObject>(); u["role"] = "user"; u["content"] = pendingUser;
  String body; serializeJson(req, body);
  req.clear();

  String headers = "x-api-key: " + cfg::c.key + "\r\nanthropic-version: 2026-10-21\r\n";
  if (fb) headers += "anthropic-beta: server-side-fallback-2026-07-01\r\n";
  String resp;
  st = SENDING;
  int status = httpsPost("https://api.anthropic.com/v1/messages", headers, body, resp);
  body = String();
  if (status < 0) return false;

  JsonDocument doc;
  DeserializationError de = deserializeJson(doc, resp);
  resp = String();
  if (status != 200) { errMsg = httpErrorText(status, doc); return false; }
  if (de) { errMsg = std::string("Resposta invalida: ") + de.c_str(); return false; }
  const char* stop = doc["stop_reason"] | "";
  if (strcmp(stop, "refusal") == 0) { errMsg = "A IA recusou responder esta pergunta."; return false; }
  std::string text;
  for (JsonObject b : doc["content"].as<JsonArray>()) {
    if (strcmp(b["type"] | "", "text") == 0) { if (!text.empty()) text += "\n"; text += (const char*)(b["text"] | ""); }
  }
  if (strcmp(stop, "max_tokens") == 0) text += "\n[resposta cortada]";
  if (text.empty()) { errMsg = "A IA nao devolveu texto."; return false; }
  std::string raw; serializeJson(doc["content"], raw);
  out.user = pendingUser; out.text = text; out.raw = raw;
  return true;
}

static bool askCompat(Turn& out) {
  JsonDocument req;
  req["model"] = cfg::c.model;
  JsonArray msgs = req["messages"].to<JsonArray>();
  JsonObject s = msgs.add<JsonObject>(); s["role"] = "system"; s["content"] = SYSTEM_PROMPT;
  if (withHist) for (auto& t : hist) {
    JsonObject u = msgs.add<JsonObject>(); u["role"] = "user"; u["content"] = t.user;
    JsonObject a = msgs.add<JsonObject>(); a["role"] = "assistant"; a["content"] = t.text;
  }
  JsonObject u = msgs.add<JsonObject>(); u["role"] = "user"; u["content"] = pendingUser;
  String body; serializeJson(req, body);
  req.clear();
  String headers = "Authorization: Bearer " + cfg::c.key + "\r\n";
  String resp;
  st = SENDING;
  int status = httpsPost(cfg::c.baseUrl + "/chat/completions", headers, body, resp);
  body = String();
  if (status < 0) return false;
  JsonDocument doc;
  DeserializationError de = deserializeJson(doc, resp);
  resp = String();
  if (status != 200) { errMsg = httpErrorText(status, doc); return false; }
  if (de) { errMsg = std::string("Resposta invalida: ") + de.c_str(); return false; }
  const char* txt = doc["choices"][0]["message"]["content"] | (const char*)nullptr;
  if (!txt) { errMsg = "A IA nao devolveu texto."; return false; }
  out.user = pendingUser; out.text = txt; out.raw = "";
  const char* fin = doc["choices"][0]["finish_reason"] | "";
  if (strcmp(fin, "length") == 0) out.text += "\n[resposta cortada]";
  return true;
}

static void taskFn(void*) {
  Turn t;
  bool ok = false;
  st = CONNECTING;
  if (!wifiConnectBlocking(20000)) {
    errMsg = "Nao conectou no Wi-Fi '" + std::string(cfg::c.ssid.c_str()) + "'";
  } else {
    ok = (cfg::c.provider == PROV_CLAUDE) ? askClaude(t) : askCompat(t);
  }
  if (cancelled) { cancelled = false; errMsg = "Cancelado"; st = IDLE; }
  else if (ok) {
    lastText = t.text;
    if (withHist) {
      if ((int)hist.size() >= MAX_TURNS) hist.clear();   // conversa cheia: recomeca do zero
      hist.push_back(std::move(t));
    }
    st = DONE;
  } else st = FAILED;
  doneSeq++;
  task = nullptr;
  if (offWhenDone) { offWhenDone = false; WiFi.disconnect(true); WiFi.mode(WIFI_OFF); }
  vTaskDelete(nullptr);
}

bool start(const std::string& userUtf8, bool useHistory) {
  if (busy()) return false;
  pendingUser = userUtf8;
  if (const char* p = configProblem()) { errMsg = p; st = FAILED; doneSeq++; return false; }
  withHist = useHistory;
  offWhenDone = false;
  errMsg.clear();
  cancelled = false;
  t0 = millis();
  st = CONNECTING;
  if (xTaskCreatePinnedToCore(taskFn, "ai", 16384, nullptr, 1, &task, 0) != pdPASS) {
    task = nullptr; st = FAILED; errMsg = "Sem memoria para iniciar"; doneSeq++; return false;
  }
  return true;
}

} // namespace ai
