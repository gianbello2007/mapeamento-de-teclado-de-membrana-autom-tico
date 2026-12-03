#include "calc.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint32_t defaultRandom() { return (uint32_t)rand(); }
uint32_t (*calcRandom)() = defaultRandom;

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#ifndef M_E
#define M_E 2.71828182845904523536
#endif

// ------------------------------------------------------------------
//  Texto dos tokens (\x80.. = glifos especiais do font5x7.h)
// ------------------------------------------------------------------
static const char* const TOK_TXT[T_COUNT] = {
  "0", "1", "2", "3", "4", "5", "6", "7", "8", "9",
  ".", "\x8A", "\x8B",
  "+", "-", "\x86", "\x87",
  "^(", "\x89\x81(",
  "\x82", "\x83", "\x84", "!", "%",
  "\x88", "\x85", "\x85", "\x8C", "\x8D",
  "(", ")", ",",
  "P", "C",
  "\x80", "e", "Ans", "Ran#",
  "A", "B", "C", "D", "E", "F", "X", "Y", "M",
  "\x81(", "\x83\x81(", "log(", "ln(", "10^(", "e^(",
  "sin(", "cos(", "tan(", "sin\x84(", "cos\x84(", "tan\x84(",
  "sinh(", "cosh(", "tanh(", "sinh\x84(", "cosh\x84(", "tanh\x84(",
  "Pol(", "Rec(",
};

const char* tokText(uint8_t t) { return t < T_COUNT ? TOK_TXT[t] : "?"; }
bool tokIsFunc(uint8_t t) { return (t >= T_SQRT && t <= T_REC) || t == T_POW || t == T_XROOT; }
bool tokContinuesAns(uint8_t t) {
  switch (t) {
    case T_ADD: case T_SUB: case T_MUL: case T_DIV: case T_POW: case T_XROOT:
    case T_SQR: case T_CUBE: case T_INV: case T_FACT: case T_PCT:
    case T_NPR: case T_NCR: case T_DEGM: case T_RADM: case T_GRAM:
      return true;
    default: return false;
  }
}

// ------------------------------------------------------------------
//  Avaliador (descida recursiva)
// ------------------------------------------------------------------
namespace {

struct Parser {
  const uint8_t* t; int n; int p;
  CalcState& st;
  CalcErr err = E_OK; int errPos = 0; int depth = 0;

  Parser(const uint8_t* tk, int nn, CalcState& s) : t(tk), n(nn), p(0), st(s) {}

  int peek() const { return p < n ? t[p] : -1; }
  bool failed() const { return err != E_OK; }
  double fail(CalcErr e, int at = -1) {
    if (err == E_OK) { err = e; errPos = at < 0 ? p : at; }
    return 0;
  }
  double ck(double v) {
    if (!failed() && (!isfinite(v) || fabs(v) >= 1e100)) return fail(E_MATH);
    return v;
  }

  static bool isDigit(int k) { return k >= T_D0 && k <= T_D9; }
  static bool isNumStart(int k) { return isDigit(k) || k == T_DOT || k == T_EXP; }
  static bool isVar(int k) { return k >= T_VA && k <= T_VM; }
  static bool canStartOperand(int k) {
    return isNumStart(k) || k == T_LPAR || k == T_PI || k == T_E || k == T_ANS ||
           k == T_RAN || isVar(k) || (k >= T_SQRT && k <= T_REC);
  }

  double toRad(double x) const {
    switch (st.angle) { case ANG_DEG: return x * M_PI / 180.0;
                        case ANG_GRA: return x * M_PI / 200.0; default: return x; }
  }
  double fromRad(double x) const {
    switch (st.angle) { case ANG_DEG: return x * 180.0 / M_PI;
                        case ANG_GRA: return x * 200.0 / M_PI; default: return x; }
  }
  // converte valor dado na unidade u para a unidade atual
  double unitToMode(double x, int u) const {
    double r = (u == T_DEGM) ? x * M_PI / 180.0 : (u == T_GRAM) ? x * M_PI / 200.0 : x;
    return fromRad(r);
  }
  // periodo de 1/4 de volta na unidade atual (para senos/cossenos exatos)
  double quarter() const { return st.angle == ANG_DEG ? 90.0 : st.angle == ANG_GRA ? 100.0 : M_PI / 2; }

  double number() {
    int start = p;
    char buf[40]; int bl = 0; bool dot = false, any = false;
    while (p < n && (isDigit(t[p]) || t[p] == T_DOT)) {
      if (t[p] == T_DOT) { if (dot) return fail(E_SYNTAX); dot = true; buf[bl++] = '.'; }
      else { buf[bl++] = (char)('0' + t[p]); any = true; }
      if (bl > 30) return fail(E_SYNTAX);
      p++;
    }
    if (!any) {
      if (p < n && t[p] == T_EXP && bl == 0) { buf[bl++] = '1'; }  // "E3" = 1E3
      else return fail(E_SYNTAX, start);
    }
    if (p < n && t[p] == T_EXP) {
      p++;
      buf[bl++] = 'e';
      if (p < n && (t[p] == T_NEG || t[p] == T_SUB)) { buf[bl++] = '-'; p++; }
      else if (p < n && t[p] == T_ADD) p++;
      int ed = 0;
      while (p < n && isDigit(t[p])) { if (ed < 3) buf[bl++] = (char)('0' + t[p]); ed++; p++; }
      if (ed == 0 || ed > 2) return fail(E_SYNTAX);
    }
    buf[bl] = 0;
    return ck(strtod(buf, nullptr));
  }

  // fecha parentese opcional (Casio permite omitir no fim)
  void closeParen() {
    if (p < n && t[p] == T_RPAR) { p++; return; }
    if (p < n) fail(E_SYNTAX);
  }

  double factorial(double v) {
    if (v < 0 || v != floor(v) || v > 69) return fail(E_MATH);
    double r = 1; for (int i = 2; i <= (int)v; i++) r *= i;
    return r;
  }

  double powSafe(double b, double e) {
    if (b == 0 && e < 0) return fail(E_MATH);
    if (b < 0 && e != floor(e)) {
      double inv = 1.0 / e, ri = round(inv);
      if (fabs(inv - ri) < 1e-9 && fmod(fabs(ri), 2.0) == 1.0) return -pow(-b, e);
      return fail(E_MATH);
    }
    if (b == 0 && e == 0) return fail(E_MATH);
    return ck(pow(b, e));
  }

  double trig(int f, double x) {
    double q = quarter();
    double k = x / q;                      // multiplos exatos de 90 graus
    bool exact = fabs(k - round(k)) < 1e-12 && fabs(x) < 1e15;
    long ki = exact ? (long)round(k) : 0;
    long m = ((ki % 4) + 4) % 4;
    double lim = st.angle == ANG_DEG ? 9e9 : st.angle == ANG_RAD ? 1.5e8 : 1e10;
    if (fabs(x) >= lim) return fail(E_MATH);
    switch (f) {
      case T_SIN: if (exact) return (double)(m == 1 ? 1 : m == 3 ? -1 : 0); return sin(toRad(x));
      case T_COS: if (exact) return (double)(m == 0 ? 1 : m == 2 ? -1 : 0); return cos(toRad(x));
      default:
        if (exact) { if (m == 1 || m == 3) return fail(E_MATH); return 0.0; }
        { double c = cos(toRad(x)); if (fabs(c) < 1e-15) return fail(E_MATH);
          return ck(tan(toRad(x))); }
    }
  }

  double applyFunc(int f, double a) {
    switch (f) {
      case T_SQRT: if (a < 0) return fail(E_MATH); return sqrt(a);
      case T_CBRT: return cbrt(a);
      case T_LOG:  if (a <= 0) return fail(E_MATH); return log10(a);
      case T_LN:   if (a <= 0) return fail(E_MATH); return log(a);
      case T_10X:  return ck(pow(10.0, a));
      case T_EXPF: return ck(exp(a));
      case T_SIN: case T_COS: case T_TAN: return trig(f, a);
      case T_ASIN: if (fabs(a) > 1) return fail(E_MATH); return fromRad(asin(a));
      case T_ACOS: if (fabs(a) > 1) return fail(E_MATH); return fromRad(acos(a));
      case T_ATAN: return fromRad(atan(a));
      case T_SINH: return ck(sinh(a));
      case T_COSH: return ck(cosh(a));
      case T_TANH: return tanh(a);
      case T_ASINH: return asinh(a);
      case T_ACOSH: if (a < 1) return fail(E_MATH); return acosh(a);
      case T_ATANH: if (fabs(a) >= 1) return fail(E_MATH); return atanh(a);
    }
    return fail(E_SYNTAX);
  }

  double primary() {
    if (++depth > 40) { depth--; return fail(E_STACK); }
    double v = 0;
    int k = peek();
    if (k < 0) v = fail(E_SYNTAX);
    else if (isNumStart(k)) v = number();
    else if (k == T_LPAR) { p++; v = expr(); if (!failed()) closeParen(); }
    else if (k == T_PI) { p++; v = M_PI; }
    else if (k == T_E) { p++; v = M_E; }
    else if (k == T_ANS) { p++; v = st.ans; }
    else if (k == T_RAN) { p++; v = (calcRandom() % 1000) / 1000.0; }
    else if (isVar(k)) { p++; v = st.vars[k - T_VA]; }
    else if (k == T_POL || k == T_REC) {
      p++;
      double a = expr();
      if (!failed() && peek() != T_COMMA) fail(E_SYNTAX);
      if (!failed()) p++;
      double b = failed() ? 0 : expr();
      if (!failed()) closeParen();
      if (!failed()) {
        double x, y;
        if (k == T_POL) { x = hypot(a, b); y = fromRad(atan2(b, a)); }
        else            { x = a * cos(toRad(b)); y = a * sin(toRad(b)); }
        if (fabs(x) < 1e-13 * fabs(a)) x = 0;
        if (fabs(y) < 1e-13 * fabs(a)) y = 0;
        st.vars[V_E] = x; st.vars[V_F] = y;   // como na fx-82MS: E e F
        v = ck(x);
      }
    }
    else if (k >= T_SQRT && k <= T_ATANH) {
      p++;
      double a = expr();
      if (!failed()) closeParen();
      if (!failed()) v = ck(applyFunc(k, a));
    }
    else v = fail(E_SYNTAX);
    depth--;
    return v;
  }

  double postfix() {
    double v = primary();
    while (!failed()) {
      int k = peek();
      if (k == T_SQR) { p++; v = ck(v * v); }
      else if (k == T_CUBE) { p++; v = ck(v * v * v); }
      else if (k == T_INV) { p++; if (v == 0) return fail(E_MATH, p - 1); v = 1.0 / v; }
      else if (k == T_FACT) { p++; v = factorial(v); }
      else if (k == T_PCT) { p++; v = v / 100.0; }
      else if (k == T_DEGM || k == T_RADM || k == T_GRAM) { p++; v = unitToMode(v, k); }
      else if (k == T_DMS) {
        p++;
        // graus°minutos°segundos°
        const double div[2] = {60.0, 3600.0};
        for (int i = 0; i < 2; i++) {
          int save = p;
          if (!isNumStart(peek())) break;
          double m = number();
          if (failed()) return 0;
          if (peek() == T_DMS) { p++; v += (v < 0 ? -m : m) / div[i]; }
          else { p = save; break; }
        }
      }
      else if (k == T_POW || k == T_XROOT) {
        p++;
        double e = expr();
        if (failed()) return 0;
        closeParen();
        if (failed()) return 0;
        if (k == T_POW) v = powSafe(v, e);
        else { if (v == 0) return fail(E_MATH); v = powSafe(e, 1.0 / v); }
      }
      else break;
    }
    return v;
  }

  // a⌟b  ou  a⌟b⌟c
  double frac() {
    double a = postfix();
    if (failed() || peek() != T_FRAC) return a;
    p++;
    double b = postfix();
    if (failed()) return 0;
    if (peek() == T_FRAC) {
      p++;
      double c = postfix();
      if (failed()) return 0;
      if (c == 0) return fail(E_MATH);
      return ck(a + (a < 0 ? -b : b) / c);
    }
    if (b == 0) return fail(E_MATH);
    return ck(a / b);
  }

  double unary() {
    if (peek() == T_NEG || peek() == T_SUB || peek() == T_ADD) {
      bool neg = peek() != T_ADD;
      if (++depth > 40) { depth--; return fail(E_STACK); }
      p++;
      double v = unary();
      depth--;
      return neg ? -v : v;
    }
    return frac();
  }

  // multiplicacao implicita: 2π, 3(4), 2sin(30), AB ...
  double implicit() {
    double v = unary();
    while (!failed() && canStartOperand(peek())) v = ck(v * frac());
    return v;
  }

  double perm() {
    double v = implicit();
    while (!failed() && (peek() == T_NPR || peek() == T_NCR)) {
      int k = t[p++];
      double r = implicit();
      if (failed()) return 0;
      if (v != floor(v) || r != floor(r) || v < 0 || r < 0 || r > v || v >= 1e10) return fail(E_MATH);
      double res = 1;
      if (k == T_NPR) { for (double i = 0; i < r; i++) { res *= (v - i); if (res >= 1e100) return fail(E_MATH); } }
      else {
        double rr = (r > v - r) ? v - r : r;
        for (double i = 1; i <= rr; i++) { res = res * (v - rr + i) / i; if (res >= 1e100) return fail(E_MATH); }
        res = round(res);
      }
      v = res;
    }
    return v;
  }

  double mul() {
    double v = perm();
    while (!failed() && (peek() == T_MUL || peek() == T_DIV)) {
      int k = t[p++];
      int at = p;
      double r = perm();
      if (failed()) return 0;
      if (k == T_MUL) v = ck(v * r);
      else { if (r == 0) return fail(E_MATH, at); v = ck(v / r); }
    }
    return v;
  }

  double expr() {
    if (++depth > 40) { depth--; return fail(E_STACK); }
    double v = mul();
    while (!failed() && (peek() == T_ADD || peek() == T_SUB)) {
      int k = t[p++];
      double r = mul();
      if (failed()) break;
      v = ck(k == T_ADD ? v + r : v - r);
    }
    depth--;
    return v;
  }
};

} // namespace

EvalResult calcEval(const uint8_t* tok, int n, CalcState& st) {
  EvalResult r = {0, E_OK, 0};
  if (n <= 0) { r.err = E_SYNTAX; return r; }
  CalcState backup = st;
  Parser ps(tok, n, st);
  double v = ps.expr();
  if (!ps.failed() && ps.p != n) ps.fail(E_SYNTAX);
  if (!ps.failed()) v = ps.ck(v);
  if (ps.failed()) { st = backup; r.err = ps.err; r.errPos = ps.errPos > n ? n : ps.errPos; return r; }
  if (fabs(v) < 1e-99) v = 0;
  r.v = v;
  return r;
}

// ------------------------------------------------------------------
//  Formatacao
// ------------------------------------------------------------------
// remove zeros a direita da parte decimal
static void trimZeros(char* s) {
  char* dot = strchr(s, '.');
  if (!dot) return;
  char* e = s + strlen(s) - 1;
  while (e > dot && *e == '0') *e-- = 0;
  if (e == dot) *e = 0;
}

// mantissa com 'sig' algarismos significativos + expoente
static void fmtSci(double v, int sig, bool trim, char* out, size_t sz) {
  char buf[40];
  snprintf(buf, sizeof buf, "%.*e", sig - 1, v);
  char* e = strchr(buf, 'e');
  int ex = atoi(e + 1);
  *e = 0;
  if (trim) trimZeros(buf);
  snprintf(out, sz, "%s" "\x8A" "%d", buf, ex);
}

// algarismos significativos -> arredonda v para 10 digitos
static double round10(double v) {
  char buf[32];
  snprintf(buf, sizeof buf, "%.9e", v);
  return strtod(buf, nullptr);
}

void fmtNumber(double v, const CalcState& st, char* out, size_t sz) {
  if (v == 0 && st.dmode != DM_FIX) { snprintf(out, sz, "0"); return; }
  double a = fabs(round10(v));
  if (st.dmode == DM_SCI) {
    int sig = st.dnum == 0 ? 10 : st.dnum;
    fmtSci(v, sig, false, out, sz);
    return;
  }
  if (st.dmode == DM_FIX) {
    char buf[48];
    if (a < 1e10) {
      snprintf(buf, sizeof buf, "%.*f", st.dnum, v);
      int digits = 0; for (char* c = buf; *c; c++) if (*c >= '0' && *c <= '9') digits++;
      if (digits <= 11) { snprintf(out, sz, "%s", buf); return; }
    }
    fmtSci(v, 10, true, out, sz);
    return;
  }
  // NORM 1 / NORM 2
  double lo = (st.dnum == 2) ? 1e-9 : 1e-2;
  if (a >= 1e10 || a < lo) { fmtSci(v, 10, true, out, sz); return; }
  int intDigits = a >= 1 ? (int)floor(log10(a)) + 1 : 1;
  int dec = 10 - intDigits;
  if (a < 1) {                              // 0.00xxxx: conta zeros a esquerda
    int lead = (int)floor(-log10(a));
    dec = 10 + lead;
    if (dec > 18) dec = 18;
  }
  if (dec < 0) dec = 0;
  char buf[48];
  snprintf(buf, sizeof buf, "%.*f", dec, v);
  trimZeros(buf);
  if (strcmp(buf, "-0") == 0) strcpy(buf, "0");
  snprintf(out, sz, "%s", buf);
}

int engNaturalExp(double v) {
  if (v == 0) return 0;
  int e = (int)floor(log10(fabs(round10(v))));
  return (int)(floor(e / 3.0) * 3);
}

void fmtEng(double v, int engExp, char* out, size_t sz) {
  double m = v / pow(10.0, engExp);
  char buf[40];
  double am = fabs(m);
  int intDigits = am >= 1 ? (int)floor(log10(am)) + 1 : 1;
  int dec = 10 - intDigits; if (dec < 0) dec = 0;
  if (am < 1 && am > 0) { int lead = (int)floor(-log10(am)); dec = 10 + lead; if (dec > 15) dec = 15; }
  snprintf(buf, sizeof buf, "%.*f", dec, m);
  trimZeros(buf);
  snprintf(out, sz, "%s" "\x8A" "%d", buf, engExp);
}

bool fmtFraction(double v, bool mixed, char* out, size_t sz) {
  double x = fabs(v);
  if (x >= 1e10) return false;
  // fracao continua
  long long h0 = 0, h1 = 1, k0 = 1, k1 = 0;
  double r = x;
  long long num = 0, den = 1; bool ok = false;
  for (int it = 0; it < 40; it++) {
    double a = floor(r);
    if (a > 1e12) break;
    long long ai = (long long)a;
    long long h2 = ai * h1 + h0, k2 = ai * k1 + k0;
    if (k2 > 9999999999LL || h2 > 99999999999LL) break;
    h0 = h1; h1 = h2; k0 = k1; k1 = k2;
    if (fabs((double)h1 / (double)k1 - x) <= 1e-10 * (x > 1 ? x : 1)) { num = h1; den = k1; ok = true; break; }
    double fpart = r - a;
    if (fpart < 1e-15) break;
    r = 1.0 / fpart;
  }
  if (!ok || den == 1) return false;
  char sb[48]; snprintf(sb, sizeof sb, "%lld%lld", num, den);
  if (strlen(sb) > 10) return false;        // limite de 10 digitos, como na Casio
  const char* sg = v < 0 ? "-" : "";
  if (mixed && num > den)
    snprintf(out, sz, "%s%lld" "\x88" "%lld" "\x88" "%lld", sg, num / den, num % den, den);
  else
    snprintf(out, sz, "%s%lld" "\x88" "%lld", sg, num, den);
  return true;
}

void fmtDMS(double v, char* out, size_t sz) {
  double a = fabs(v);
  if (a >= 1e7) { snprintf(out, sz, "%.10g", v); return; }
  long d = (long)floor(a);
  double rem = (a - d) * 60.0;
  long m = (long)floor(rem + 1e-9);
  double s = (rem - m) * 60.0;
  if (s < 0) s = 0;
  s = round(s * 100.0) / 100.0;
  if (s >= 60.0) { s -= 60.0; m++; }
  if (m >= 60) { m -= 60; d++; }
  char sb[16]; snprintf(sb, sizeof sb, "%.2f", s); trimZeros(sb);
  snprintf(out, sz, "%s%ld" "\x85" "%ld" "\x85" "%s" "\x85", v < 0 ? "-" : "", d, m, sb);
}

double roundToDisplay(double v, const CalcState& st) {
  char buf[48];
  fmtNumber(v, st, buf, sizeof buf);
  for (char* c = buf; *c; c++) if ((uint8_t)*c == 0x8A) *c = 'e';
  return strtod(buf, nullptr);
}
