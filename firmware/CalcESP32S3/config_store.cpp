#include <Preferences.h>
#include "config_store.h"

namespace cfg {

AppConfig c;

static const char* DEFAULT_CODE = "1.2.3";   // "1.2.3 =" (na calculadora normal daria Syntax ERROR)
static const char* CLAUDE_MODEL = "claude-opus-5-5";

void load() {
  Preferences p; p.begin("cfg", true);
  c.ssid     = p.getString("ssid", "");
  c.pass     = p.getString("pass", "");
  c.provider = p.getUChar("prov", PROV_CLAUDE);
  c.baseUrl  = p.getString("url", "");
  c.model    = p.getString("model", CLAUDE_MODEL);
  c.key      = p.getString("key", "");
  c.effort   = p.getString("eff", "low");
  c.code     = p.getString("code", DEFAULT_CODE);
  c.insecureTls = p.getBool("insec", false);
  p.end();
  if (c.code.length() == 0) c.code = DEFAULT_CODE;
}

void save() {
  Preferences p; p.begin("cfg", false);
  p.putString("ssid", c.ssid);   p.putString("pass", c.pass);
  p.putUChar("prov", c.provider); p.putString("url", c.baseUrl);
  p.putString("model", c.model); p.putString("key", c.key);
  p.putString("eff", c.effort);  p.putString("code", c.code);
  p.putBool("insec", c.insecureTls);
  p.end();
}

String maskedKey() {
  if (c.key.length() == 0) return "(nenhuma)";
  if (c.key.length() <= 8) return "****";
  return c.key.substring(0, 6) + "..." + c.key.substring(c.key.length() - 4);
}

const char* providerName() {
  if (c.provider == PROV_CLAUDE) return "Claude (Anthropic)";
  return "compativel OpenAI";
}

void printStatus(Stream& o) {
  o.println(F("------ CONFIGURACAO ------"));
  o.printf("Wi-Fi   : %s\n", c.ssid.length() ? c.ssid.c_str() : "(nao configurado)");
  o.printf("IA      : %s\n", providerName());
  if (c.provider == PROV_COMPAT) o.printf("URL     : %s\n", c.baseUrl.c_str());
  o.printf("Modelo  : %s\n", c.model.c_str());
  if (c.provider == PROV_CLAUDE) o.printf("Esforco : %s\n", c.effort.c_str());
  o.printf("Chave   : %s\n", maskedKey().c_str());
  o.printf("Codigo  : %s  (digite na calculadora e aperte =)\n", c.code.c_str());
  o.printf("TLS     : %s\n", c.insecureTls ? "SEM verificacao (inseguro)" : "verificado");
  o.println(F("--------------------------"));
}

void printHelp(Stream& o) {
  o.println(F("Comandos de configuracao (um por linha):"));
  o.println(F("  WIFI nome;senha"));
  o.println(F("  IA claude <chave>          (Anthropic, modelo claude-opus-5-5)"));
  o.println(F("  IA gemini <chave>          (Google AI Studio)"));
  o.println(F("  IA groq <chave>            (Groq)"));
  o.println(F("  IA openai <chave>          (OpenAI)"));
  o.println(F("  IA openrouter <chave>      (OpenRouter)"));
  o.println(F("  IA custom <url_base> <modelo> <chave>   (qualquer API compativel com OpenAI)"));
  o.println(F("  MODELO <id>                troca o modelo"));
  o.println(F("  ESFORCO low|medium|high    (so Claude; low = respostas mais rapidas)"));
  o.println(F("  CODIGO <digitos e pontos>  codigo secreto (padrao 1.2.3)"));
  o.println(F("  TLS seguro|inseguro"));
  o.println(F("  STATUS | TESTE | ESQUECER"));
}

static void preset(const String& name, const String& key) {
  c.key = key;
  if (name == "claude" || name == "anthropic") {
    c.provider = PROV_CLAUDE; c.baseUrl = ""; c.model = CLAUDE_MODEL;
  } else {
    c.provider = PROV_COMPAT;
    if (name == "gemini")          { c.baseUrl = "https://generativelanguage.googleapis.com/v1beta/openai"; c.model = "gemini-2.5-flash"; }
    else if (name == "groq")       { c.baseUrl = "https://api.groq.com/openai/v1"; c.model = "llama-3.3-70b-versatile"; }
    else if (name == "openai")     { c.baseUrl = "https://api.openai.com/v1"; c.model = "gpt-4o-mini"; }
    else if (name == "openrouter") { c.baseUrl = "https://openrouter.ai/api/v1"; c.model = "openrouter/auto"; }
  }
}

bool handleCommand(const String& lineIn, Stream& o) {
  String line = lineIn; line.trim();
  int sp = line.indexOf(' ');
  String cmd = (sp < 0 ? line : line.substring(0, sp)); cmd.toUpperCase();
  String arg = (sp < 0 ? "" : line.substring(sp + 1)); arg.trim();

  if (cmd == "WIFI") {
    int semi = arg.indexOf(';');
    if (arg.length() == 0) { o.println(F("Uso: WIFI nome;senha")); return true; }
    c.ssid = semi < 0 ? arg : arg.substring(0, semi);
    c.pass = semi < 0 ? "" : arg.substring(semi + 1);
    save();
    o.printf("OK: Wi-Fi '%s' salvo.\n", c.ssid.c_str());
    return true;
  }
  if (cmd == "IA") {
    int s2 = arg.indexOf(' ');
    String prov = (s2 < 0 ? arg : arg.substring(0, s2)); prov.toLowerCase();
    String rest = (s2 < 0 ? "" : arg.substring(s2 + 1)); rest.trim();
    if (prov == "custom") {
      int a = rest.indexOf(' '), b = rest.indexOf(' ', a + 1);
      if (a < 0 || b < 0) { o.println(F("Uso: IA custom <url_base> <modelo> <chave>")); return true; }
      c.provider = PROV_COMPAT;
      c.baseUrl = rest.substring(0, a);
      c.model = rest.substring(a + 1, b);
      c.key = rest.substring(b + 1); c.key.trim();
    } else if (prov == "claude" || prov == "anthropic" || prov == "gemini" || prov == "groq" ||
               prov == "openai" || prov == "openrouter") {
      if (rest.length() == 0) { o.println(F("Falta a chave. Ex.: IA claude sk-ant-...")); return true; }
      preset(prov, rest);
    } else { o.println(F("Provedor desconhecido. Use: claude, gemini, groq, openai, openrouter ou custom")); return true; }
    while (c.baseUrl.endsWith("/")) c.baseUrl.remove(c.baseUrl.length() - 1);
    save();
    o.printf("OK: IA = %s, modelo %s, chave %s\n", providerName(), c.model.c_str(), maskedKey().c_str());
    return true;
  }
  if (cmd == "MODELO" || cmd == "MODEL") {
    if (!arg.length()) { o.printf("Modelo atual: %s\n", c.model.c_str()); return true; }
    c.model = arg; save(); o.printf("OK: modelo = %s\n", c.model.c_str()); return true;
  }
  if (cmd == "ESFORCO" || cmd == "EFFORT") {
    arg.toLowerCase();
    if (arg != "low" && arg != "medium" && arg != "high") { o.println(F("Use: ESFORCO low|medium|high")); return true; }
    c.effort = arg; save(); o.printf("OK: esforco = %s\n", c.effort.c_str()); return true;
  }
  if (cmd == "CODIGO" || cmd == "CODE") {
    bool ok = arg.length() >= 3 && arg.length() <= 20;
    for (size_t i = 0; i < arg.length(); i++) if (!isdigit(arg[i]) && arg[i] != '.') ok = false;
    if (!ok) { o.println(F("Codigo invalido: use 3 a 20 caracteres, so digitos e '.'")); return true; }
    c.code = arg; save(); o.printf("OK: codigo secreto = %s  (digite e aperte =)\n", c.code.c_str()); return true;
  }
  if (cmd == "TLS") {
    arg.toLowerCase();
    c.insecureTls = (arg == "inseguro" || arg == "insecure");
    save();
    o.println(c.insecureTls ? F("TLS SEM verificacao de certificado (use so para teste).")
                            : F("TLS com verificacao de certificado."));
    return true;
  }
  if (cmd == "STATUS") { printStatus(o); return true; }
  if (cmd == "ESQUECER" || cmd == "FORGET") {
    Preferences p; p.begin("cfg", false); p.clear(); p.end();
    load(); o.println(F("OK: Wi-Fi, chave e codigo apagados.")); return true;
  }
  if (cmd == "AJUDA" || cmd == "HELP") { printHelp(o); return true; }
  return false;
}

} // namespace cfg
