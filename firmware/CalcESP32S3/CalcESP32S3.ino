// =====================================================================
//  CalcESP32S3 - calculadora cientifica estilo fx-82MS
//  Teclado: membrana original AL82MS-B-2R (19 vias) direto nos GPIOs
//  Display: JLX12832G-509 (ST7567, 128x32, SPI)
//
//  Placa: "ESP32S3 Dev Module"  |  USB CDC On Boot: Enabled
//  Serial: 115200  - comandos: L=mapear teclas  P=relatorio  R=monitor
//                               T=teste display  H=ajuda  AJUDA=config IA/Wi-Fi
//
//  Modo oculto: digite o codigo secreto (padrao 1.2.3) e aperte "=".
// =====================================================================
#include <Arduino.h>
#include <Preferences.h>
#include "esp_sleep.h"
#include "driver/rtc_io.h"
#include "driver/gpio.h"
#include "config.h"
#include "keys.h"
#include "lcd.h"
#include "keypad.h"
#include "calc.h"
#include "font5x7.h"
#include "console.h"
#include "config_store.h"
#include "ai.h"
#include "apps.h"

DualSerial Con;   // console nas duas portas USB

#define MAXTOK  99
#define HIST_N  12
#define RTC_MAGIC 0xCA1C0002

// memoria que sobrevive ao OFF (deep sleep), como na calculadora original
RTC_DATA_ATTR static uint32_t rtcMagic;
RTC_DATA_ATTR static CalcState st;

// ---- edicao ----
static uint8_t buf[MAXTOK];
static int  len = 0, cur = 0;
static bool insertMode = true;
static bool fShift = false, fAlpha = false, fHyp = false;
enum Pend : uint8_t { P_NONE, P_STO, P_RCL };
static Pend pend = P_NONE;

// ---- visualizacao ----
enum View : uint8_t { VW_EDIT, VW_RESULT, VW_ERROR };
static View view = VW_EDIT;
enum ResFmt : uint8_t { RF_DEC, RF_FRAC, RF_DMS, RF_ENG };
static ResFmt resFmt = RF_DEC;
static bool   fracMixed = true;
static int    engExp = 0;
static double result = 0;
static char   resLabel[4] = "";
static CalcErr lastErr = E_OK;
static int    errPos = 0;

enum Menu : uint8_t { M_NONE, M_ANG, M_DISP, M_FIX, M_SCI, M_NORM, M_SET, M_CLR, M_DRG, M_CONTRAST };
static Menu menu = M_NONE;

struct Hist { uint8_t t[MAXTOK]; uint8_t n; double v; };
static Hist hist[HIST_N];
static int histCount = 0, histIdx = -1;

static uint8_t  contrast = LCD_CONTRAST_DEFAULT;
static uint32_t lastActivity = 0;
static bool     dirty = true;

static const char VAR_NAMES[V_COUNT] = {'A','B','C','D','E','F','X','Y','M'};

// =====================================================================
//  Configuracoes (NVS)
// =====================================================================
static void loadSettings() {
  Preferences p; p.begin("calc", true);
  st.angle = (Angle)p.getUChar("ang", ANG_DEG);
  st.dmode = (DispMode)p.getUChar("dm", DM_NORM);
  st.dnum  = p.getUChar("dn", 1);
  contrast = p.getUChar("ctr", LCD_CONTRAST_DEFAULT);
  p.end();
}
static void saveSettings() {
  Preferences p; p.begin("calc", false);
  p.putUChar("ang", st.angle); p.putUChar("dm", st.dmode);
  p.putUChar("dn", st.dnum);   p.putUChar("ctr", contrast);
  p.end();
}

// =====================================================================
//  Edicao
// =====================================================================
static void clearEntry() {
  len = cur = 0; view = VW_EDIT; fHyp = false; pend = P_NONE;
  histIdx = -1; resLabel[0] = 0;
}

static void insertTok(uint8_t t) {
  if (view == VW_RESULT) {
    len = 0;
    if (tokContinuesAns(t)) buf[len++] = T_ANS;   // "+" depois do "=" continua com Ans
    cur = len; view = VW_EDIT; resLabel[0] = 0;
  }
  histIdx = -1;
  if (insertMode || cur >= len) {
    if (len >= MAXTOK) return;
    memmove(buf + cur + 1, buf + cur, len - cur);
    buf[cur] = t; len++; cur++;
  } else {
    buf[cur++] = t;
  }
}

static void delTok() {
  if (view == VW_RESULT) { view = VW_EDIT; cur = len; return; }
  if (insertMode) {
    if (cur > 0) { memmove(buf + cur - 1, buf + cur, len - cur); len--; cur--; }
  } else {
    if (cur < len) { memmove(buf + cur, buf + cur + 1, len - cur - 1); len--; }
    else if (cur > 0) { len--; cur--; }
  }
}

static void pushHist(double v) {
  if (histCount > 0 && hist[0].n == len && !memcmp(hist[0].t, buf, len)) { hist[0].v = v; return; }
  for (int i = (histCount < HIST_N ? histCount : HIST_N - 1); i > 0; i--) hist[i] = hist[i - 1];
  memcpy(hist[0].t, buf, len); hist[0].n = len; hist[0].v = v;
  if (histCount < HIST_N) histCount++;
}

static void loadHist(int i) {
  histIdx = i;
  memcpy(buf, hist[i].t, hist[i].n); len = hist[i].n; cur = len;
  result = hist[i].v; resFmt = RF_DEC; resLabel[0] = 0; view = VW_RESULT;
}

// avalia a expressao; retorna true se OK
static bool isSecretCode() {
  if (len == 0 || len != (int)cfg::c.code.length()) return false;
  for (int i = 0; i < len; i++) {
    char c = buf[i] == T_DOT ? '.' : (buf[i] <= T_D9 ? '0' + buf[i] : 0);
    if (c != cfg::c.code[i]) return false;
  }
  return true;
}

static bool evaluate() {
  if (len == 0) return false;
  if (isSecretCode()) { clearEntry(); apps::open(&st); return false; }
  EvalResult r = calcEval(buf, len, st);
  if (r.err != E_OK) { lastErr = r.err; errPos = r.errPos; view = VW_ERROR; return false; }
  st.ans = r.v; result = r.v; resFmt = RF_DEC; resLabel[0] = 0;
  // como na Casio: conta com a b/c (sem ponto decimal) responde em fracao
  bool hasFrac = memchr(buf, T_FRAC, len) != nullptr, hasDot = memchr(buf, T_DOT, len) != nullptr;
  if (hasFrac && !hasDot) { char tmp[32]; if (fmtFraction(r.v, true, tmp, sizeof tmp)) { resFmt = RF_FRAC; fracMixed = true; } }
  view = VW_RESULT; cur = len;
  pushHist(r.v); histIdx = -1;
  return true;
}

// valor "atual": resultado na tela ou expressao sendo digitada
static bool currentValue(double& v) {
  if (view == VW_EDIT && len > 0) { if (!evaluate()) return false; v = result; return true; }
  if (view == VW_RESULT) { v = result; return true; }
  v = st.ans; return true;
}

static void memAdd(int sign) {
  double v;
  if (!currentValue(v)) return;
  double m = st.vars[V_M] + sign * v;
  if (fabs(m) >= 1e100) { lastErr = E_MATH; errPos = len; view = VW_ERROR; return; }
  st.vars[V_M] = m; st.ans = v; result = v; view = VW_RESULT;
}

static int varForKey(KeyId k) {
  switch (k) {
    case K_NEG: return V_A;   case K_DMS: return V_B;  case K_HYP: return V_C;
    case K_SIN: return V_D;   case K_COS: return V_E;  case K_TAN: return V_F;
    case K_RPAR: return V_X;  case K_COMMA: return V_Y; case K_MPLUS: return V_M;
    default: return -1;
  }
}

static void doStoRcl(Pend p, int vi) {
  if (p == P_STO) {
    double v; if (!currentValue(v)) return;
    st.vars[vi] = v; result = v;
  } else {
    result = st.vars[vi];
  }
  st.ans = result; resFmt = RF_DEC; view = VW_RESULT;
  resLabel[0] = VAR_NAMES[vi]; resLabel[1] = '='; resLabel[2] = 0;
}

// =====================================================================
//  Desligar (OFF) e acordar pela tecla ON
// =====================================================================
static void waitAllReleased() { uint32_t t0 = millis(); while (millis() - t0 < 80) { if (kb::anyPressed()) t0 = millis(); delay(5); } }

static void powerOff() {
  saveSettings();
  lcd::clear(); lcd::flush(); lcd::sleep();
  waitAllReleased();
  int a = -1, b = BTN_BOOT;
  if (!kb::keyPins(K_ON, a, b)) { a = -1; b = BTN_BOOT; }
  Con.printf("OFF. Acorda com ON (GPIO%d<->GPIO%d)\n", a, b);
  Con.flush();
  bool rtcOk = rtc_gpio_is_valid_gpio((gpio_num_t)b) && (a < 0 || rtc_gpio_is_valid_gpio((gpio_num_t)a));
  if (rtcOk) {
    if (a >= 0) {
      rtc_gpio_init((gpio_num_t)a);
      rtc_gpio_set_direction((gpio_num_t)a, RTC_GPIO_MODE_OUTPUT_ONLY);
      rtc_gpio_set_level((gpio_num_t)a, 0);
      rtc_gpio_hold_en((gpio_num_t)a);
    }
    rtc_gpio_init((gpio_num_t)b);
    rtc_gpio_set_direction((gpio_num_t)b, RTC_GPIO_MODE_INPUT_ONLY);
    rtc_gpio_pulldown_dis((gpio_num_t)b);
    rtc_gpio_pullup_en((gpio_num_t)b);
    esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_PERIPH, ESP_PD_OPTION_ON);
    esp_sleep_enable_ext0_wakeup((gpio_num_t)b, 0);
    esp_deep_sleep_start();                      // reinicia no setup() ao acordar
  }
  // pinos nao-RTC: light sleep
  if (a >= 0) gpio_set_level((gpio_num_t)a, 0);
  gpio_wakeup_enable((gpio_num_t)b, GPIO_INTR_LOW_LEVEL);
  esp_sleep_enable_gpio_wakeup();
  esp_light_sleep_start();
  gpio_wakeup_disable((gpio_num_t)b);
  if (a >= 0) gpio_set_level((gpio_num_t)a, 1);
  lcd::begin(contrast);
  waitAllReleased();
  clearEntry();
  lastActivity = millis();
  dirty = true;
}

// =====================================================================
//  Menus (MODE, CLR, DRG)
// =====================================================================
static int digitOf(KeyId k) {
  switch (k) {
    case K_0: return 0; case K_1: return 1; case K_2: return 2; case K_3: return 3; case K_4: return 4;
    case K_5: return 5; case K_6: return 6; case K_7: return 7; case K_8: return 8; case K_9: return 9;
    default: return -1;
  }
}

static void handleMenu(KeyId k) {
  int d = digitOf(k);
  if (k == K_AC || k == K_ON) { if (menu == M_CONTRAST) saveSettings(); menu = M_NONE; return; }
  switch (menu) {
    case M_ANG:
      if (k == K_MODE) menu = M_DISP;
      else if (d >= 1 && d <= 3) { st.angle = (Angle)(d - 1); saveSettings(); menu = M_NONE; }
      break;
    case M_DISP:
      if (k == K_MODE) menu = M_SET;
      else if (d == 1) menu = M_FIX; else if (d == 2) menu = M_SCI; else if (d == 3) menu = M_NORM;
      break;
    case M_FIX:  if (d >= 0) { st.dmode = DM_FIX; st.dnum = d; saveSettings(); menu = M_NONE; } break;
    case M_SCI:  if (d >= 0) { st.dmode = DM_SCI; st.dnum = d; saveSettings(); menu = M_NONE; } break;
    case M_NORM: if (d == 1 || d == 2) { st.dmode = DM_NORM; st.dnum = d; saveSettings(); menu = M_NONE; } break;
    case M_SET:
      if (k == K_MODE) menu = M_ANG;
      else if (d == 1) menu = M_CONTRAST;
      else if (d == 2) { menu = M_NONE; kb::learn(); waitAllReleased(); }
      else if (d == 3) { kb::printReport(Con); menu = M_NONE; }
      break;
    case M_CONTRAST:
      if (k == K_LEFT && contrast > 0) contrast--;
      else if (k == K_RIGHT && contrast < 63) contrast++;
      else if (k == K_EQ || k == K_MODE) { saveSettings(); menu = M_NONE; }
      lcd::setContrast(contrast);
      break;
    case M_CLR:
      if (d == 1) { st.vars[V_M] = 0; }
      else if (d == 2) { st.angle = ANG_DEG; st.dmode = DM_NORM; st.dnum = 1; saveSettings(); }
      else if (d == 3) { memset(st.vars, 0, sizeof st.vars); st.ans = 0; st.angle = ANG_DEG;
                         st.dmode = DM_NORM; st.dnum = 1; histCount = 0; saveSettings(); clearEntry(); }
      if (d >= 1 && d <= 3) menu = M_NONE;
      break;
    case M_DRG:
      if (d >= 1 && d <= 3) { menu = M_NONE; insertTok(d == 1 ? T_DEGM : d == 2 ? T_RADM : T_GRAM); }
      break;
    default: menu = M_NONE;
  }
}

// =====================================================================
//  Teclas
// =====================================================================
static void handleNormal(KeyId k) {
  int d = digitOf(k);
  if (d >= 0) { insertTok(T_D0 + d); return; }
  switch (k) {
    case K_DOT:   insertTok(T_DOT); break;
    case K_EXP:   insertTok(T_EXP); break;
    case K_ADD:   insertTok(T_ADD); break;
    case K_SUB:   insertTok(T_SUB); break;
    case K_MUL:   insertTok(T_MUL); break;
    case K_DIV:   insertTok(T_DIV); break;
    case K_NEG:   insertTok(T_NEG); break;
    case K_LPAR:  insertTok(T_LPAR); break;
    case K_RPAR:  insertTok(T_RPAR); break;
    case K_COMMA: insertTok(T_COMMA); break;
    case K_ANS:   insertTok(T_ANS); break;
    case K_XINV:  insertTok(T_INV); break;
    case K_NCR:   insertTok(T_NCR); break;
    case K_POL:   insertTok(T_POL); break;
    case K_XCUBE: insertTok(T_CUBE); break;
    case K_XSQR:  insertTok(T_SQR); break;
    case K_SQRT:  insertTok(T_SQRT); break;
    case K_POW:   insertTok(T_POW); break;
    case K_LOG:   insertTok(T_LOG); break;
    case K_LN:    insertTok(T_LN); break;
    case K_ABC:
      if (view == VW_RESULT) { if (resFmt == RF_FRAC) resFmt = RF_DEC; else { resFmt = RF_FRAC; fracMixed = true; } }
      else insertTok(T_FRAC);
      break;
    case K_DMS:
      if (view == VW_RESULT) resFmt = RF_DMS; else insertTok(T_DMS);
      break;
    case K_HYP:   fHyp = !fHyp; break;
    case K_SIN: case K_COS: case K_TAN: {
      int i = k - K_SIN;
      insertTok(fHyp ? T_SINH + i : T_SIN + i); fHyp = false; break;
    }
    case K_RCL:   pend = P_RCL; break;
    case K_ENG:
      if (view == VW_RESULT) {
        if (resFmt != RF_ENG) { resFmt = RF_ENG; engExp = engNaturalExp(result); }
        else if (engExp > -99) engExp -= 3;
      }
      break;
    case K_MPLUS: memAdd(+1); break;
    case K_DEL:   delTok(); break;
    case K_AC:    clearEntry(); break;
    case K_EQ:    evaluate(); break;
    case K_LEFT:
      if (view == VW_RESULT) { view = VW_EDIT; cur = len; }
      else cur = cur > 0 ? cur - 1 : len;
      break;
    case K_RIGHT:
      if (view == VW_RESULT) { view = VW_EDIT; cur = 0; }
      else cur = cur < len ? cur + 1 : 0;
      break;
    case K_UP:
      if (histCount == 0) break;
      if (view != VW_RESULT || histIdx < 0) loadHist(view == VW_RESULT && histCount > 1 ? 1 : 0);
      else if (histIdx < histCount - 1) loadHist(histIdx + 1);
      break;
    case K_DOWN:
      if (histIdx > 0) loadHist(histIdx - 1);
      break;
    case K_MODE:  menu = M_ANG; break;
    default: break;
  }
}

static void handleShift(KeyId k) {
  switch (k) {
    case K_XINV:  insertTok(T_FACT); break;
    case K_NCR:   insertTok(T_NPR); break;
    case K_POL:   insertTok(T_REC); break;
    case K_XCUBE: insertTok(T_CBRT); break;
    case K_POW:   insertTok(T_XROOT); break;
    case K_LOG:   insertTok(T_10X); break;
    case K_LN:    insertTok(T_EXPF); break;
    case K_SIN: case K_COS: case K_TAN: {
      int i = k - K_SIN;
      insertTok(fHyp ? T_ASINH + i : T_ASIN + i); fHyp = false; break;
    }
    case K_HYP:   fHyp = true; fShift = true; break;            // SHIFT hyp sin = sinh^-1
    case K_ABC:                                                   // d/c
      if (view == VW_RESULT) { if (resFmt == RF_FRAC) fracMixed = !fracMixed; else { resFmt = RF_FRAC; fracMixed = false; } }
      break;
    case K_DMS:   if (view == VW_RESULT) resFmt = RF_DEC; break;  // <- (sexagesimal -> decimal)
    case K_RCL:   pend = P_STO; break;
    case K_ENG:                                                   // <- ENG
      if (view == VW_RESULT) {
        if (resFmt != RF_ENG) { resFmt = RF_ENG; engExp = engNaturalExp(result) + 3; }
        else if (engExp < 99) engExp += 3;
      }
      break;
    case K_MPLUS: memAdd(-1); break;                              // M-
    case K_DEL:   insertMode = !insertMode; break;                // INS
    case K_AC:    powerOff(); break;                              // OFF
    case K_0:     if (view == VW_RESULT) { result = roundToDisplay(result, st); st.ans = result; } break; // Rnd
    case K_DOT:   insertTok(T_RAN); break;                        // Ran#
    case K_EXP:   insertTok(T_PI); break;                         // pi
    case K_ANS:   menu = M_DRG; break;                            // DRG>
    case K_EQ:    insertTok(T_PCT); evaluate(); break;            // %
    case K_MODE:  menu = M_CLR; break;                            // CLR
    case K_COMMA: case K_1: case K_2: break;                      // ; S-SUM S-VAR (modo SD nao implementado)
    default:      handleNormal(k); break;
  }
}

static void handleAlpha(KeyId k) {
  int vi = varForKey(k);
  if (vi >= 0) insertTok(T_VA + vi);
  else if (k == K_LN) insertTok(T_E);                             // ALPHA ln = e
}

static void handleKey(KeyId k) {
  lastActivity = millis();
  dirty = true;
  if (apps::active()) {
    apps::Action a = apps::onKey(k);
    if (a == apps::A_POWEROFF) { clearEntry(); powerOff(); }
    else if (a == apps::A_EXIT) { clearEntry(); fShift = fAlpha = false; }
    return;
  }
  if (k == K_ON) { menu = M_NONE; fShift = fAlpha = false; clearEntry(); return; }
  if (menu != M_NONE) { handleMenu(k); return; }
  if (k == K_SHIFT) { fShift = !fShift; fAlpha = false; return; }
  if (k == K_ALPHA) { fAlpha = !fAlpha; fShift = false; return; }
  bool sh = fShift, al = fAlpha;
  fShift = fAlpha = false;

  if (pend != P_NONE) {
    Pend p = pend; pend = P_NONE;
    int vi = varForKey(k);
    if (vi >= 0) doStoRcl(p, vi);
    return;
  }
  if (view == VW_ERROR) {
    if (k == K_AC) clearEntry();
    else if (k == K_LEFT || k == K_RIGHT) { view = VW_EDIT; cur = errPos > len ? len : errPos; }
    return;
  }
  if (al) handleAlpha(k);
  else if (sh) handleShift(k);
  else handleNormal(k);
}

// =====================================================================
//  Desenho da tela
// =====================================================================
static char     exprStr[MAXTOK * 8 + 1];
static uint16_t tokPos[MAXTOK + 1];
static int      scroll = 0;

static void buildExpr() {
  int n = 0;
  for (int i = 0; i < len; i++) {
    tokPos[i] = n;
    const char* s = tokText(buf[i]);
    while (*s && n < (int)sizeof(exprStr) - 1) exprStr[n++] = *s++;
  }
  tokPos[len] = n;
  exprStr[n] = 0;
}

static void annunciator(int x, const char* s, bool inv) {
  lcd::drawText(x, 0, s);
  if (inv) lcd::invertRect(x - 1, 0, lcd::textWidth(s) + 1, 8);
}

static void drawStatus() {
  if (fShift) annunciator(1, "S", true);
  if (fAlpha) annunciator(10, "A", true);
  if (st.vars[V_M] != 0) annunciator(19, "M", false);
  if (fHyp) annunciator(28, "hyp", false);
  if (pend == P_STO) annunciator(50, "STO", false);
  if (pend == P_RCL) annunciator(50, "RCL", false);
  if (st.dmode == DM_FIX) annunciator(74, "FIX", false);
  if (st.dmode == DM_SCI) annunciator(74, "SCI", false);
  annunciator(98, st.angle == ANG_DEG ? "D" : st.angle == ANG_RAD ? "R" : "G", true);
  if (histCount > 0 && (view != VW_RESULT || histIdx < histCount - 1)) lcd::drawText(110, 0, G_UP);
  if (view == VW_RESULT && histIdx > 0) lcd::drawText(116, 0, G_DOWN);
}

static void drawResult() {
  char s[48];
  switch (resFmt) {
    case RF_FRAC: if (!fmtFraction(result, fracMixed, s, sizeof s)) fmtNumber(result, st, s, sizeof s); break;
    case RF_DMS:  fmtDMS(result, s, sizeof s); break;
    case RF_ENG:  fmtEng(result, engExp, s, sizeof s); break;
    default:      fmtNumber(result, st, s, sizeof s); break;
  }
  int labelW = 0;
  if (resLabel[0]) { lcd::drawText(0, 24, resLabel); labelW = lcd::textWidth(resLabel) + 2; }
  int n = strlen(s);
  int sx = (n * 12 <= lcd::W - labelW) ? 2 : 1;
  int x = lcd::W - n * 6 * sx + 1;
  lcd::drawText(x, 18, s, sx, 2);
}

static void drawMenu() {
  switch (menu) {
    case M_ANG:  lcd::drawText(0, 4, "Deg   Rad   Gra"); lcd::drawText(6, 16, "1     2     3");
                 lcd::drawText(0, 25, "MODE: mais opcoes"); break;
    case M_DISP: lcd::drawText(0, 4, "Fix   Sci   Norm"); lcd::drawText(6, 16, "1     2     3"); break;
    case M_FIX:  lcd::drawText(0, 8, "Fix 0~9?"); break;
    case M_SCI:  lcd::drawText(0, 8, "Sci 0~9?"); break;
    case M_NORM: lcd::drawText(0, 8, "Norm 1~2?"); break;
    case M_SET:  lcd::drawText(0, 0, "1:Contraste");
                 lcd::drawText(0, 8, "2:Remapear teclas");
                 lcd::drawText(0, 16, "3:Mapa na Serial");
                 lcd::drawText(0, 24, "AC:sair"); break;
    case M_CONTRAST: {
      char t[24]; snprintf(t, sizeof t, "Contraste: %d", contrast);
      lcd::drawText(0, 0, t);
      lcd::fillRect(0, 12, 2 + contrast * 2, 8, true);
      lcd::drawText(0, 24, G_LARR " " G_RARR " ajusta  =:ok"); break;
    }
    case M_CLR:  lcd::drawText(0, 4, "Mcl   Mode  All"); lcd::drawText(6, 16, "1     2     3"); break;
    case M_DRG:  lcd::drawText(0, 4, "D     R     G"); lcd::drawText(0, 16, "1     2     3"); break;
    default: break;
  }
}

static void render() {
  lcd::clear();
  if (menu != M_NONE) { drawMenu(); lcd::flush(); return; }
  drawStatus();

  if (view == VW_ERROR) {
    lcd::drawText(0, 9, lastErr == E_MATH ? "Math ERROR" : lastErr == E_STACK ? "Stack ERROR" : "Syntax ERROR");
    lcd::drawText(0, 17, "[AC] : Cancel");
    lcd::drawText(0, 25, "[" G_LARR "][" G_RARR "]: Goto");
    lcd::flush();
    return;
  }

  buildExpr();
  int total = tokPos[len];
  int cpos = tokPos[cur > len ? len : cur];
  const int COLS = 21;
  if (view == VW_RESULT) scroll = 0;
  else {
    if (cpos < scroll) scroll = cpos;
    if (cpos > scroll + COLS - 1) scroll = cpos - (COLS - 1);
    if (scroll > 0 && total - scroll < COLS - 1) scroll = total - (COLS - 1) < 0 ? 0 : total - (COLS - 1);
  }
  for (int i = 0; i < COLS && scroll + i < total; i++)
    lcd::drawChar(i * 6, 8, (uint8_t)exprStr[scroll + i]);

  if (view == VW_EDIT && ((millis() / 450) & 1) == 0) {
    int cx = (cpos - scroll) * 6;
    if (insertMode) lcd::fillRect(cx > 0 ? cx - 1 : 0, 8, 1, 8, true);
    else            lcd::fillRect(cx, 15, 5, 1, true);
  }

  if (view == VW_RESULT) drawResult();
  else if (len == 0) lcd::drawText(lcd::W - 12 * 2 + 1 + 12, 18, "0", 2, 2);
  lcd::flush();
}

// =====================================================================
//  Serial
// =====================================================================
static String   lineBuf;
static uint32_t lineT = 0, testSeq = 0;
static bool     testPending = false;

static void runLine(String line) {
  line.trim();
  if (!line.length()) return;
  if (line.length() == 1) {
    switch (toupper(line[0])) {
      case 'L': kb::learn(); waitAllReleased(); dirty = true; return;
      case 'P': kb::printReport(Con); return;
      case 'R': kb::rawMonitor(Con); return;
      case 'T': lcd::testPattern(); delay(3000); dirty = true; return;
      case 'H': case '?':
        Con.println(F("L=mapear teclas  P=relatorio do mapa  R=monitor de pares  T=teste do display"));
        cfg::printHelp(Con);
        return;
    }
  }
  String up = line; up.toUpperCase();
  if (up == "TESTE" || up == "TEST") {
    if (ai::busy()) { Con.println(F("A IA esta ocupada, tente daqui a pouco.")); return; }
    testSeq = ai::seq();
    if (ai::start("Responda apenas: OK, estou funcionando.", false)) {
      testPending = true;
      Con.println(F("Testando Wi-Fi e IA..."));
    } else Con.printf("Falhou: %s\n", ai::error().c_str());
    return;
  }
  if (!cfg::handleCommand(line, Con)) Con.println(F("Comando desconhecido. Envie AJUDA para ver a lista."));
}

static void serialCommands() {
  while (Con.available()) {
    char c = Con.read();
    lineT = millis();
    if (c == '\n' || c == '\r') { String l = lineBuf; lineBuf = ""; runLine(l); }
    else if (lineBuf.length() < 400) lineBuf += c;
  }
  // linha sem Enter (ex.: botoes L/P/R/T da pagina): executa apos 300 ms
  if (lineBuf.length() && millis() - lineT > 300) { String l = lineBuf; lineBuf = ""; runLine(l); }

  if (testPending && ai::seq() != testSeq) {
    testPending = false;
    if (ai::state() == ai::DONE) Con.printf("IA OK (%lu ms): %s\n", (unsigned long)ai::elapsedMs(), ai::lastAnswer().c_str());
    else Con.printf("ERRO: %s\n", ai::error().c_str());
    if (!apps::active()) ai::wifiOff();
  }
}

static uint32_t hwRandom() { return (uint32_t)random(0x7FFFFFFF); }

// =====================================================================
void setup() {
  Con.begin(115200);
  esp_sleep_wakeup_cause_t wc = esp_sleep_get_wakeup_cause();
  if (wc == ESP_SLEEP_WAKEUP_EXT0) rtc_gpio_deinit(GPIO_NUM_0);
  pinMode(BTN_BOOT, INPUT_PULLUP);

  if (rtcMagic != RTC_MAGIC) {
    memset(&st, 0, sizeof st);
    rtcMagic = RTC_MAGIC;
  }
  loadSettings();
  cfg::load();
  calcRandom = hwRandom;

  lcd::begin(contrast);
  kb::begin();

  if (!kb::hasMap()) {
    lcd::clear();
    lcd::drawText(0, 0, "Teclado sem mapa.");
    lcd::drawText(0, 8, "Iniciando o");
    lcd::drawText(0, 16, "mapeamento guiado...");
    lcd::flush();
    delay(2500);
    kb::learn();
  } else if (wc != ESP_SLEEP_WAKEUP_EXT0) {
    lcd::clear();
    lcd::drawText(14, 4, "CalcESP32S3", 1, 2);
    lcd::drawText(0, 24, "BOOT 1s = mapear");
    lcd::flush();
    delay(900);
  }
  waitAllReleased();
  lastActivity = millis();
  dirty = true;
  Con.println(F("CalcESP32S3 pronta. H = ajuda (teclado), AJUDA = config de IA/Wi-Fi"));
}

void loop() {
  static uint32_t tScan = 0, tBlink = 0, tBoot = 0;
  uint32_t now = millis();

  if (now - tScan >= 5) {
    tScan = now;
    KeyId k = kb::poll();
    if (k != K_NONE) handleKey(k);
  }

  // BOOT segurado 1 s -> mapeamento
  if (digitalRead(BTN_BOOT) == LOW) {
    if (!tBoot) tBoot = now;
    else if (now - tBoot > 1000) { kb::learn(); waitAllReleased(); tBoot = 0; dirty = true; lastActivity = millis(); }
  } else tBoot = 0;

  serialCommands();

  if (apps::active()) {
    apps::tick();
    if (!apps::active()) dirty = true;              // saiu do modo oculto
    else if (apps::needsRender()) apps::render();
  } else apps::tick();
  if (!apps::active()) {
    if (now - tBlink >= 225) { tBlink = now; if (view == VW_EDIT && menu == M_NONE) dirty = true; }
    if (dirty) { dirty = false; render(); }
  }

  if (!apps::busy() && !testPending && millis() - lastActivity > (uint32_t)AUTO_OFF_MIN * 60000UL) {
    if (apps::active()) apps::onKey(K_ON);          // fecha o modo oculto antes de desligar
    clearEntry();
    powerOff();
  }
}
