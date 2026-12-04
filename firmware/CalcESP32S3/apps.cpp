#include <Arduino.h>
#include <WiFi.h>
#include <functional>
#include <string>
#include <vector>
#include "apps.h"
#include "lcd.h"
#include "font5x7.h"
#include "textutil.h"
#include "mathapps.h"
#include "config_store.h"
#include "ai.h"

namespace apps {

// ==================================================================
//  Infraestrutura de telas
// ==================================================================
struct Screen {
  bool sh = false, al = false, hyp = false;
  virtual ~Screen() {}
  virtual void key(KeyId k) = 0;
  virtual void draw() = 0;
  virtual void tick() {}
  virtual bool animated() { return false; }   // redesenhar periodicamente (cursor, contador)
};

static std::vector<Screen*> stack, graveyard;
static CalcState* cst = nullptr;
static bool isOpen = false, dirty = true;
static Action pendingAction = A_NONE;
static uint32_t lastAnim = 0;
static std::string toast; static uint32_t toastUntil = 0;

static Screen* top() { return stack.empty() ? nullptr : stack.back(); }
static void push(Screen* s) { stack.push_back(s); dirty = true; }
static void pop() {
  if (stack.empty()) return;
  graveyard.push_back(stack.back()); stack.pop_back(); dirty = true;
  if (stack.empty()) pendingAction = A_EXIT;
}
static void showToast(const std::string& s, uint32_t ms = 2500) { toast = s; toastUntil = millis() + ms; dirty = true; }

// ---- desenho ----
// desenha barra de titulo invertida corretamente
static void titleBarInv(const std::string& left, const std::string& right = "") {
  lcd::fillRect(0, 0, 128, 7, false);
  lcd::drawSmall(1, 1, left.c_str(), right.empty() ? 31 : 31 - (int)right.size() - 1);
  if (!right.empty()) lcd::drawSmall(128 - 4 * (int)right.size(), 1, right.c_str());
  lcd::invertRect(0, 0, 128, 7);
}
static void scrollbar(int y0, int h, int first, int visible, int total) {
  if (total <= visible) return;
  int th = h * visible / total; if (th < 2) th = 2;
  int maxFirst = total - visible;
  int ty = y0 + (h - th) * (first > maxFirst ? maxFirst : first) / maxFirst;
  for (int y = y0; y < y0 + h; y += 2) lcd::pixel(127, y, true);
  lcd::fillRect(126, ty, 2, th, true);
}
static void drawToast() {
  if (!toast.size()) return;
  if ((int32_t)(millis() - toastUntil) > 0) { toast.clear(); return; }
  std::vector<std::string> w; wrapText(toast, 30, w);
  int n = w.size() > 3 ? 3 : (int)w.size();
  int h = n * 6 + 3, y0 = 32 - h;
  lcd::fillRect(0, y0, 128, h, false);
  for (int i = 0; i < n; i++) lcd::drawSmall(2, y0 + 2 + i * 6, w[i].c_str());
  lcd::invertRect(0, y0, 128, h);
}
static bool blinkOn() { return ((millis() / 400) & 1) == 0; }

// ==================================================================
//  Mapeamentos de teclas
// ==================================================================
static int digitOf(KeyId k) {
  switch (k) {
    case K_0: return 0; case K_1: return 1; case K_2: return 2; case K_3: return 3; case K_4: return 4;
    case K_5: return 5; case K_6: return 6; case K_7: return 7; case K_8: return 8; case K_9: return 9;
    default: return -1;
  }
}
// 26 teclas de funcao -> letras a..z (na ordem das fileiras do teclado)
static int letterIndex(KeyId k) {
  if (k >= K_XINV && k <= K_MPLUS) return k - K_XINV;   // 22 teclas: a..v
  switch (k) { case K_MUL: return 22; case K_DIV: return 23; case K_ADD: return 24; case K_SUB: return 25; default: return -1; }
}
static const char* const SYM_KEYS[26] = {
  "^-1", "[", "]", "^3", "/", G_SQRT, G_SQ, "^", "log(", "ln(",
  "-", G_DEG, ":", "sin(", "cos(", "tan(",
  "=", "%", "(", ")", ";", "+",
  "*", "/", "+", "-",
};
static const char SYM_DIGITS[10] = { '_', '!', '?', '"', '\'', '@', '#', '<', '>', '&' };

// tecla -> token da calculadora (formularios); -1 = nao e token
static int keyToTok(KeyId k, bool sh, bool al, bool hyp) {
  if (al) {
    switch (k) {
      case K_NEG: return T_VA; case K_DMS: return T_VB; case K_HYP: return T_VC;
      case K_SIN: return T_VD; case K_COS: return T_VE; case K_TAN: return T_VF;
      case K_RPAR: return T_VX; case K_COMMA: return T_VY; case K_MPLUS: return T_VM;
      case K_LN: return T_E;
      default: return -1;
    }
  }
  int d = digitOf(k);
  if (d >= 0 && !sh) return T_D0 + d;
  if (sh) {
    switch (k) {
      case K_XINV: return T_FACT; case K_NCR: return T_NPR; case K_POL: return T_REC; case K_XCUBE: return T_CBRT;
      case K_POW: return T_XROOT; case K_LOG: return T_10X; case K_LN: return T_EXPF;
      case K_SIN: return hyp ? T_ASINH : T_ASIN; case K_COS: return hyp ? T_ACOSH : T_ACOS; case K_TAN: return hyp ? T_ATANH : T_ATAN;
      case K_DOT: return T_RAN; case K_EXP: return T_PI;
      default: break;   // demais: igual ao normal
    }
  }
  switch (k) {
    case K_DOT: return T_DOT; case K_EXP: return T_EXP; case K_ADD: return T_ADD; case K_SUB: return T_SUB;
    case K_MUL: return T_MUL; case K_DIV: return T_DIV; case K_NEG: return T_NEG; case K_LPAR: return T_LPAR;
    case K_RPAR: return T_RPAR; case K_COMMA: return T_COMMA; case K_ANS: return T_ANS; case K_XINV: return T_INV;
    case K_NCR: return T_NCR; case K_POL: return T_POL; case K_XCUBE: return T_CUBE; case K_XSQR: return T_SQR;
    case K_SQRT: return T_SQRT; case K_POW: return T_POW; case K_LOG: return T_LOG; case K_LN: return T_LN;
    case K_ABC: return T_FRAC; case K_DMS: return T_DMS;
    case K_SIN: return hyp ? T_SINH : T_SIN; case K_COS: return hyp ? T_COSH : T_COS; case K_TAN: return hyp ? T_TANH : T_TAN;
    default: return -1;
  }
}

// ==================================================================
//  Lista (menu)
// ==================================================================
struct MenuScreen : Screen {
  std::string title;
  std::vector<std::string> items;
  std::function<void(int)> onSelect;
  int sel = 0, first = 0;
  MenuScreen(const std::string& t, std::vector<std::string> it, std::function<void(int)> cb)
    : title(t), items(std::move(it)), onSelect(std::move(cb)) {}
  void key(KeyId k) override {
    int n = items.size();
    if (!n) { if (k == K_AC || k == K_EQ) pop(); return; }
    int d = digitOf(k);
    if (k == K_UP) sel = (sel + n - 1) % n;
    else if (k == K_DOWN) sel = (sel + 1) % n;
    else if (k == K_LEFT) sel = sel >= 3 ? sel - 3 : 0;
    else if (k == K_RIGHT) sel = sel + 3 < n ? sel + 3 : n - 1;
    else if (k == K_EQ) { onSelect(sel); return; }
    else if (d >= 1 && d <= n && d <= 9) { sel = d - 1; onSelect(sel); return; }
    else if (k == K_AC || k == K_DEL) { pop(); return; }
    if (sel < first) first = sel;
    if (sel > first + 2) first = sel - 2;
  }
  void draw() override {
    titleBarInv(title);
    for (int i = 0; i < 3 && first + i < (int)items.size(); i++) {
      int idx = first + i, y = 8 + i * 8;
      if (idx < 9) lcd::drawChar(0, y, '1' + idx);
      lcd::drawText(9, y, items[idx].substr(0, 19).c_str());
      if (idx == sel) lcd::invertRect(0, y - 1, 125, 9);
    }
    scrollbar(8, 24, first, 3, items.size());
  }
};

// ==================================================================
//  Visualizador de texto (resultados, ajuda, status)
// ==================================================================
struct LinesScreen : Screen {
  std::string title;
  std::vector<std::string> lines;
  std::function<void()> onAns;
  int first = 0;
  LinesScreen(const std::string& t, const std::vector<std::string>& raw, std::function<void()> ans = nullptr)
    : title(t), onAns(std::move(ans)) {
    for (auto& s : raw) { std::vector<std::string> w; wrapText(s, 31, w); for (auto& x : w) lines.push_back(x); }
  }
  int maxFirst() { int m = (int)lines.size() - 4; return m < 0 ? 0 : m; }
  void key(KeyId k) override {
    if (k == K_UP) first = first > 0 ? first - 1 : 0;
    else if (k == K_DOWN) first = first < maxFirst() ? first + 1 : maxFirst();
    else if (k == K_LEFT) first = first > 4 ? first - 4 : 0;
    else if (k == K_RIGHT) first = first + 4 < maxFirst() ? first + 4 : maxFirst();
    else if (k == K_ANS && onAns) onAns();
    else if (k == K_AC || k == K_EQ || k == K_DEL) pop();
  }
  void draw() override {
    titleBarInv(title, onAns ? "Ans:IA" : "");
    for (int i = 0; i < 4 && first + i < (int)lines.size(); i++) lcd::drawSmall(0, 8 + i * 6, lines[first + i].c_str(), 31);
    scrollbar(8, 24, first, 4, lines.size());
  }
};

// ==================================================================
//  Editor de texto com letras
// ==================================================================
struct TextEditor : Screen {
  std::string title, text;
  size_t cur;
  size_t maxLen;
  bool oneShot = false, caps = false, sym = false, digitsOnly;
  std::function<void(const std::string&)> onDone, onCancel;
  int firstRow = 0;
  static const int COLS = 31;
  TextEditor(const std::string& t, const std::string& init, size_t maxL,
             std::function<void(const std::string&)> done, std::function<void(const std::string&)> cancel = nullptr,
             bool digits = false)
    : title(t), text(init), cur(init.size()), maxLen(maxL), digitsOnly(digits), onDone(std::move(done)), onCancel(std::move(cancel)) {}
  bool animated() override { return true; }

  void ins(const char* s) {
    size_t n = strlen(s);
    if (text.size() + n > maxLen) { showToast("Limite de caracteres", 1200); return; }
    text.insert(cur, s); cur += n;
  }
  void key(KeyId k) override {
    if (k == K_SHIFT) { if (oneShot) { oneShot = false; caps = !caps; } else oneShot = true; return; }
    if (k == K_ALPHA) { sym = !sym; return; }
    if (k == K_AC && oneShot) { pendingAction = A_POWEROFF; return; }        // SHIFT AC = OFF
    if (k == K_AC) { std::string t = text; auto cb = onCancel; pop(); if (cb) cb(t); return; }
    if (k == K_EQ) {
      if (text.empty()) return;
      std::string t = text; auto cb = onDone; pop(); if (cb) cb(t); return;
    }
    if (k == K_DEL) { if (cur > 0) { text.erase(cur - 1, 1); cur--; } return; }
    if (k == K_LEFT) { cur = cur > 0 ? cur - 1 : text.size(); return; }
    if (k == K_RIGHT) { cur = cur < text.size() ? cur + 1 : 0; return; }
    if (k == K_UP) { cur = cur >= (size_t)COLS ? cur - COLS : 0; return; }
    if (k == K_DOWN) { cur = cur + COLS <= text.size() ? cur + COLS : text.size(); return; }
    if (k == K_MODE) { showHelp(); return; }
    int d = digitOf(k);
    char one[2] = {0, 0};
    if (digitsOnly) {
      if (d >= 0) { one[0] = '0' + d; ins(one); }
      else if (k == K_DOT) ins(".");
      return;
    }
    if (d >= 0) { one[0] = sym ? SYM_DIGITS[d] : '0' + d; ins(one); }
    else if (k == K_DOT) ins(sym ? "," : ".");
    else if (k == K_ANS) ins(sym ? G_PI : " ");
    else if (k == K_EXP) ins(sym ? "*10^" : ",");
    else {
      int li = letterIndex(k);
      if (li < 0) return;
      if (sym) ins(SYM_KEYS[li]);
      else { one[0] = ((oneShot != caps) ? 'A' : 'a') + li; ins(one); }
    }
    oneShot = false;
  }
  static void showHelp() {
    push(new LinesScreen("Letras  (AC volta)", {
      "Teclas e letras, por fileira:",
      "x" G_INV "=a nCr=b Pol=c x" G_CUBE "=d",
      "ab/c=e " G_SQRT "=f x" G_SQ "=g ^=h log=i ln=j",
      "(-)=k " G_DEG "'\"=l hyp=m",
      "sin=n cos=o tan=p",
      "RCL=q ENG=r (=s )=t ,=u M+=v",
      G_MUL "=w " G_DIV "=x +=y -=z",
      "Ans=espaco  EXP=virgula",
      "SHIFT=maiuscula (2x: fixa)",
      "ALPHA=simbolos (de novo: volta):",
      "1! 2? 3\" 4' 5@ 6# 7< 8> 9& 0_",
      "RCL= ENG% hyp: ,; .,",
      "nCr[ Pol] (-)- Ans" G_PI " EXP*10^",
      "x" G_INV "^-1 x" G_SQ G_SQ " x" G_CUBE "^3 " G_SQRT G_SQRT " ^^",
      "sin cos tan log ln: func(",
      G_MUL "* " G_DIV "/ ab/c/ + - ( )",
      "DEL apaga, setas movem",
      "= envia, AC volta (guarda)",
    }));
  }
  void draw() override {
    const char* mode = sym ? "SYM" : (caps ? (oneShot ? "abc" : "ABC") : (oneShot ? "Abc" : "abc"));
    if (digitsOnly) mode = "123";
    char right[24]; snprintf(right, sizeof right, "%s %u", mode, (unsigned)text.size());
    titleBarInv(title, right);
    int curRow = cur / COLS;
    if (curRow < firstRow) firstRow = curRow;
    if (curRow > firstRow + 3) firstRow = curRow - 3;
    int rows = text.size() / COLS + 1;
    for (int r = 0; r < 4; r++) {
      size_t i0 = (firstRow + r) * COLS;
      if (i0 > text.size()) break;
      lcd::drawSmall(0, 8 + r * 6, text.substr(i0, COLS).c_str());
    }
    if (blinkOn()) {
      int cx = (cur % COLS) * 4, cy = 8 + (curRow - firstRow) * 6;
      lcd::invertRect(cx > 0 ? cx - 1 : 0, cy - 1, 1, 7);
    }
    scrollbar(8, 24, firstRow, 4, rows);
    if (text.empty() && !digitsOnly) lcd::drawSmall(8, 26, "MODE: mapa das letras");
  }
};

// ==================================================================
//  Chat com IA
// ==================================================================
static std::string chatDraft;   // texto do LCD ainda nao enviado

struct ChatScreen : Screen {
  std::vector<std::string> lines;
  int first = 0;
  uint32_t seenSeq;
  bool confirmNew = false;
  std::string lastErr;
  ChatScreen() { seenSeq = ai::seq(); rebuild(); first = maxFirst(); }
  bool animated() override { return ai::busy(); }
  int visible() { return ai::busy() || confirmNew ? 3 : 4; }
  int maxFirst() { int m = (int)lines.size() - visible(); return m < 0 ? 0 : m; }

  void addWrapped(const std::string& s) { std::vector<std::string> w; wrapText(s, 31, w); for (auto& x : w) lines.push_back(x); }
  static std::string shortQ(const std::string& u) {
    std::string q = utf8ToLcd(u);
    for (auto& c : q) if (c == '\n') c = ' ';
    if (q.size() > 120) q = q.substr(0, 117) + "...";
    return "> " + q;
  }
  int rebuild() {    // retorna a linha onde comeca a ultima resposta
    lines.clear();
    int lastStart = 0;
    auto& h = ai::history();
    for (auto& t : h) {
      addWrapped(shortQ(t.user));
      lastStart = lines.size();
      addWrapped(utf8ToLcd(t.text));
      lines.push_back("");
    }
    if (ai::busy()) { addWrapped(shortQ(ai::pending())); }
    else if (!lastErr.empty()) { lastStart = lines.size(); addWrapped("! " + utf8ToLcd(lastErr)); }
    if (lines.empty()) {
      addWrapped("Pergunte o que quiser! Digite com as letras do teclado (MODE no editor mostra o mapa) e aperte = para enviar.");
      if (const char* p = ai::configProblem()) addWrapped(std::string("! ") + p + " - va em Configuracoes ou use a serial.");
    }
    return lastStart;
  }
  void send(const std::string& lcdText) {
    lastErr.clear();
    if (!ai::start(lcdToUtf8(lcdText))) { lastErr = ai::error(); chatDraft = lcdText; }
    else chatDraft.clear();
    rebuild(); first = maxFirst(); dirty = true;
  }
  void openEditor(KeyId forward) {
    ChatScreen* self = this;
    TextEditor* ed = new TextEditor("Pergunta", chatDraft, 600,
      [self](const std::string& t) { self->send(t); },
      [](const std::string& t) { chatDraft = t; });
    push(ed);
    if (forward != K_NONE) ed->key(forward);
  }
  void tick() override {
    if (ai::seq() != seenSeq) {
      seenSeq = ai::seq();
      if (ai::state() == ai::FAILED) { lastErr = ai::error(); chatDraft = utf8ToLcd(ai::pending()); }
      else if (ai::state() == ai::IDLE) { lastErr = "Cancelado."; chatDraft = utf8ToLcd(ai::pending()); }
      int s = rebuild();
      first = s > 0 ? s - 1 : 0;
      if (first > maxFirst()) first = maxFirst();
      dirty = true;
    }
  }
  void key(KeyId k) override {
    if (confirmNew) {
      if (k == K_EQ) { ai::clearHistory(); lastErr.clear(); rebuild(); first = 0; }
      confirmNew = false; return;
    }
    if (k == K_SHIFT && !ai::busy()) { openEditor(k); return; }
    if (k == K_UP) { first = first > 0 ? first - 1 : 0; return; }
    if (k == K_DOWN) { first = first < maxFirst() ? first + 1 : maxFirst(); return; }
    if (k == K_LEFT) { first = first > 4 ? first - 4 : 0; return; }
    if (k == K_RIGHT) { first = first + 4 < maxFirst() ? first + 4 : maxFirst(); return; }
    if (ai::busy()) { if (k == K_AC) ai::cancel(); return; }
    if (k == K_AC) { pop(); return; }
    if (k == K_MODE) { if (!ai::history().empty()) confirmNew = true; return; }
    if (k == K_EQ) { openEditor(K_NONE); return; }
    openEditor(k);
  }
  void draw() override {
    char right[16];
    snprintf(right, sizeof right, "%s %d/6", ai::wifiConnected() ? "wifi" : "", (int)ai::history().size());
    titleBarInv("Chat IA", right);
    int vis = visible();
    if (first > maxFirst()) first = maxFirst();
    for (int i = 0; i < vis && first + i < (int)lines.size(); i++) lcd::drawSmall(0, 8 + i * 6, lines[first + i].c_str(), 31);
    scrollbar(8, vis * 6, first, vis, lines.size());
    if (ai::busy()) {
      char s[40];
      snprintf(s, sizeof s, "%s %lus  AC:cancela", ai::state() == ai::CONNECTING ? "Conectando" : "Pensando",
               (unsigned long)(ai::elapsedMs() / 1000));
      lcd::fillRect(0, 26, 128, 6, false);
      lcd::drawSmall(1, 26, s);
      lcd::invertRect(0, 25, 128, 7);
    } else if (confirmNew) {
      lcd::fillRect(0, 26, 128, 6, false);
      lcd::drawSmall(1, 26, "Nova conversa? =sim  AC=nao");
      lcd::invertRect(0, 25, 128, 7);
    }
  }
};

static void openChatWith(const std::string& promptUtf8) {
  ChatScreen* c = new ChatScreen();
  push(c);
  if (ai::busy()) { showToast("A IA ainda esta respondendo"); return; }
  c->lastErr.clear();
  if (!ai::start(promptUtf8)) c->lastErr = ai::error();
  c->rebuild(); c->first = c->maxFirst();
}

// ==================================================================
//  Formulario dos aplicativos de matematica
// ==================================================================
static std::vector<ma::Expr> saved[32];
static bool savedInit[32];

struct FormScreen : Screen {
  int app;
  std::vector<ma::Expr>& f;
  int sel = 0, first = 0;
  size_t cur = 0;
  FormScreen(int id) : app(id), f(saved[id]) {
    const ma::AppDef& A = ma::APPS[id];
    if (!savedInit[id]) {
      f.resize(A.nFields);
      for (int i = 0; i < A.nFields; i++) f[i] = ma::textToExpr(A.f[i].def);
      savedInit[id] = true;
    }
    cur = f[0].size();
  }
  bool animated() override { return true; }
  const ma::AppDef& def() { return ma::APPS[app]; }
  void selField(int s) { sel = s; cur = f[sel].size(); if (sel < first) first = sel; if (sel > first + 2) first = sel - 2; }

  void run() {
    lcd::fillRect(0, 25, 128, 7, false); lcd::drawSmall(1, 26, "Calculando..."); lcd::invertRect(0, 25, 128, 7); lcd::flush();
    ma::Output o;
    bool ok = ma::run(app, f, *cst, o);
    if (!ok) {
      if (o.errField >= 0) selField(o.errField);
      showToast(o.error);
      return;
    }
    std::string prompt = o.aiPrompt;
    push(new LinesScreen(def().name, o.lines, [prompt]() { openChatWith(prompt); }));
  }
  void key(KeyId k) override {
    if (k == K_SHIFT) { sh = !sh; al = false; return; }
    if (k == K_ALPHA) { al = !al; sh = false; return; }
    bool s = sh, a = al; sh = al = false;
    if (k == K_AC && s) { pendingAction = A_POWEROFF; return; }
    if (k == K_HYP && !a) { hyp = !hyp; return; }
    ma::Expr& e = f[sel];
    int n = def().nFields;
    switch (k) {
      case K_UP: selField((sel + n - 1) % n); return;
      case K_DOWN: selField((sel + 1) % n); return;
      case K_LEFT: cur = cur > 0 ? cur - 1 : e.size(); return;
      case K_RIGHT: cur = cur < e.size() ? cur + 1 : 0; return;
      case K_DEL: if (cur > 0) { e.erase(e.begin() + cur - 1); cur--; } return;
      case K_AC: if (!e.empty()) { e.clear(); cur = 0; } else pop(); return;
      case K_EQ: run(); return;
      case K_MODE: push(new LinesScreen("Ajuda", {
          "Digite como na calculadora.", "X = ALPHA e depois ) ",
          "A..F, Y, M = ALPHA + tecla", G_UP G_DOWN " troca de campo",
          "= calcula   AC limpa/volta", "No resultado: Ans = explicar com a IA" })); return;
      default: break;
    }
    int t = keyToTok(k, s, a, hyp);
    if (t < 0) return;
    if (t >= T_SIN && t <= T_ATANH) hyp = false;
    if (e.size() >= 60) return;
    e.insert(e.begin() + cur, (uint8_t)t); cur++;
  }
  void draw() override {
    const ma::AppDef& A = def();
    std::string ttl = A.hint;
    if (A.f[sel].kind == ma::FK_FUNC && f[sel].empty()) ttl = "f(x): X = ALPHA e )";
    std::string right = sh ? "S" : al ? "A" : hyp ? "hyp" : "";
    titleBarInv(ttl, right);
    for (int r = 0; r < 3 && first + r < A.nFields; r++) {
      int i = first + r, y = 8 + r * 8;
      const char* lb = A.f[i].label;
      int lx = lcd::drawText(0, y, lb);
      if (i == sel) lcd::invertRect(0, y - 1, lx - 1, 9);
      // texto da expressao + posicoes dos tokens
      std::string s; std::vector<int> pos;
      for (uint8_t t : f[i]) { pos.push_back(s.size()); s += tokText(t); }
      pos.push_back(s.size());
      int cols = (124 - lx) / 6;
      int start = 0;
      if (i == sel) {
        int cp = pos[cur > f[i].size() ? f[i].size() : cur];
        if (cp > cols - 1) start = cp - (cols - 1);
        for (int c = 0; c < cols && start + c < (int)s.size(); c++) lcd::drawChar(lx + c * 6, y, (uint8_t)s[start + c]);
        if (blinkOn()) lcd::fillRect(lx + (cp - start) * 6 - 1, y, 1, 8, true);
      } else {
        for (int c = 0; c < cols && c < (int)s.size(); c++) lcd::drawChar(lx + c * 6, y, (uint8_t)s[c]);
        if ((int)s.size() > cols) lcd::drawChar(lx + (cols - 1) * 6, y, '>');
      }
    }
    scrollbar(8, 24, first, 3, A.nFields);
  }
};

static void openCategory(ma::Cat c) {
  std::vector<std::string> names; std::vector<int> ids;
  for (int i = 0; i < ma::APP_COUNT; i++) if (ma::APPS[i].cat == c) { names.push_back(ma::APPS[i].name); ids.push_back(i); }
  push(new MenuScreen(ma::CAT_NAMES[c], names, [ids](int s) { push(new FormScreen(ids[s])); }));
}

// ==================================================================
//  Configuracoes
// ==================================================================
// tela de espera que executa uma acao demorada no primeiro tick
struct BusyScreen : Screen {
  std::string msg; std::function<void()> job; bool started = false;
  BusyScreen(const std::string& m, std::function<void()> j) : msg(m), job(std::move(j)) {}
  void key(KeyId) override {}
  void draw() override { titleBarInv("Aguarde"); lcd::drawText(0, 16, msg.substr(0, 21).c_str()); }
  void tick() override {
    if (started || dirty) return;      // espera a tela ser desenhada
    started = true;
    auto j = job; pop(); j();
  }
};

static std::vector<std::string> statusLines() {
  std::vector<std::string> L;
  L.push_back("Wi-Fi: " + std::string(cfg::c.ssid.length() ? cfg::c.ssid.c_str() : "(nao configurado)"));
  if (ai::wifiConnected()) L.push_back("Conectado, IP " + std::string(WiFi.localIP().toString().c_str()));
  else L.push_back("Desconectado (liga so ao usar)");
  L.push_back(std::string("IA: ") + cfg::providerName());
  L.push_back("Modelo: " + std::string(cfg::c.model.c_str()));
  L.push_back("Chave: " + std::string(cfg::maskedKey().c_str()));
  L.push_back("Codigo secreto: " + std::string(cfg::c.code.c_str()));
  L.push_back("Provedor e chave: pela serial ou pela pagina do Web Flasher (comando AJUDA).");
  return L;
}

static void connectAndReport() {
  push(new BusyScreen("Conectando Wi-Fi...", []() {
    WiFi.disconnect(true); delay(100);
    bool ok = ai::wifiConnectBlocking(20000);
    std::vector<std::string> L;
    if (ok) { L.push_back("Conectado a " + std::string(cfg::c.ssid.c_str())); L.push_back("IP " + std::string(WiFi.localIP().toString().c_str())); }
    else { L.push_back("Nao conectou em " + std::string(cfg::c.ssid.c_str())); L.push_back("Confira a senha e o sinal. Redes de 5 GHz nao funcionam no ESP32."); }
    push(new LinesScreen("Wi-Fi", L));
  }));
}

static void askPassword(const std::string& ssid) {
  std::string init = (ssid == cfg::c.ssid.c_str()) ? std::string(cfg::c.pass.c_str()) : "";
  push(new TextEditor("Senha", init, 63, [ssid](const std::string& p) {
    cfg::c.ssid = ssid.c_str(); cfg::c.pass = lcdToUtf8(p).c_str(); cfg::save();
    connectAndReport();
  }));
}

static void wifiScan() {
  if (ai::busy()) { showToast("Espere a IA terminar"); return; }
  push(new BusyScreen("Procurando redes...", []() {
    WiFi.mode(WIFI_STA); WiFi.disconnect();
    int n = WiFi.scanNetworks();
    std::vector<std::string> names, ssids;
    for (int i = 0; i < n && i < 20; i++) {
      std::string s = WiFi.SSID(i).c_str();
      if (s.empty()) continue;
      bool dup = false; for (auto& x : ssids) if (x == s) dup = true;
      if (dup) continue;
      ssids.push_back(s);
      names.push_back(utf8ToLcd(s) + (WiFi.encryptionType(i) == WIFI_AUTH_OPEN ? " (aberta)" : ""));
    }
    WiFi.scanDelete();
    names.push_back("(digitar o nome)");
    push(new MenuScreen("Escolha a rede", names, [ssids](int s) {
      if (s < (int)ssids.size()) askPassword(ssids[s]);
      else push(new TextEditor("Nome da rede", "", 32, [](const std::string& t) { askPassword(lcdToUtf8(t)); }));
    }));
  }));
}

static void openConfig() {
  push(new MenuScreen("Configuracoes", {"Wi-Fi", "Testar IA", "Ver configuracao", "Apagar conversa", "Codigo secreto"},
    [](int s) {
      switch (s) {
        case 0: wifiScan(); break;
        case 1: openChatWith("Responda apenas: OK, estou funcionando."); break;
        case 2: push(new LinesScreen("Configuracao", statusLines())); break;
        case 3: ai::clearHistory(); chatDraft.clear(); showToast("Conversa apagada"); break;
        case 4: push(new TextEditor("Codigo (digitos e .)", cfg::c.code.c_str(), 20, [](const std::string& t) {
                  if (t.size() < 3) { showToast("Use 3 ou mais caracteres"); return; }
                  cfg::c.code = t.c_str(); cfg::save();
                  showToast("Novo codigo: " + t + " e =");
                }, nullptr, true)); break;
      }
    }));
}

// ==================================================================
//  API
// ==================================================================
void open(CalcState* st) {
  cst = st;
  for (auto* s : stack) delete s;
  stack.clear();
  isOpen = true; pendingAction = A_NONE; toast.clear();
  push(new MenuScreen("Apps", {"Chat com IA", "Calculo", "Equacoes", "Geometria analitica", "Configuracoes", "Sair"},
    [](int s) {
      switch (s) {
        case 0: push(new ChatScreen()); break;
        case 1: openCategory(ma::CAT_CALC); break;
        case 2: openCategory(ma::CAT_EQ); break;
        case 3: openCategory(ma::CAT_GEO); break;
        case 4: openConfig(); break;
        case 5: pendingAction = A_EXIT; break;
      }
    }));
}

bool active() { return isOpen; }
bool busy() { return ai::busy(); }

static void closeAll() {
  for (auto* s : stack) graveyard.push_back(s);
  stack.clear();
  isOpen = false;
  ai::shutdown();
}

Action onKey(KeyId k) {
  if (!isOpen) return A_NONE;
  dirty = true;
  if (toast.size() && k != K_SHIFT && k != K_ALPHA) { toast.clear(); }
  if (k == K_ON) { closeAll(); return A_EXIT; }
  if (Screen* s = top()) s->key(k);
  Action a = pendingAction; pendingAction = A_NONE;
  if (a == A_EXIT) closeAll();
  if (a == A_POWEROFF) closeAll();
  return a;
}

void tick() {
  for (auto* s : graveyard) delete s;
  graveyard.clear();
  if (!isOpen) return;
  if (Screen* s = top()) s->tick();
}

bool needsRender() {
  if (!isOpen) return false;
  uint32_t now = millis();
  if (toast.size() && (int32_t)(now - toastUntil) > 0) { toast.clear(); dirty = true; }
  Screen* s = top();
  if (s && s->animated() && now - lastAnim >= 200) { lastAnim = now; return true; }
  return dirty;
}

void render() {
  lcd::clear();
  if (Screen* s = top()) s->draw();
  drawToast();
  lcd::flush();
  dirty = false;
}

} // namespace apps
