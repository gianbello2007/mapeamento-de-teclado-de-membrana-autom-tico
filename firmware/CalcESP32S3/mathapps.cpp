#include "mathapps.h"
#include "textutil.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// glifos do LCD
#define SQ   "\x82"
#define CUBE "\x83"
#define RT   "\x81"
#define PI_  "\x80"
#define DEG  "\x85"

namespace ma {

const char* const CAT_NAMES[CAT_COUNT] = { "Calculo", "Equacoes", "Geometria analitica" };

const AppDef APPS[] = {
  // ---------------- calculo ----------------
  { CAT_CALC, "f(x) e derivadas", "f(x0), f'(x0), f''(x0), tangente", 2,
    {{"f(x)=", FK_FUNC, ""}, {"x0=", FK_NUM, "0"}} },
  { CAT_CALC, "Integral definida", "integral de a ate b de f(x)dx", 3,
    {{"f(x)=", FK_FUNC, ""}, {"a=", FK_NUM, "0"}, {"b=", FK_NUM, "1"}} },
  { CAT_CALC, "Raizes de f(x)", "zeros de f(x) no intervalo [a,b]", 3,
    {{"f(x)=", FK_FUNC, ""}, {"a=", FK_NUM, "-10"}, {"b=", FK_NUM, "10"}} },
  { CAT_CALC, "Limite", "lim x->a f(x)   (a=1E99: infinito)", 2,
    {{"f(x)=", FK_FUNC, ""}, {"a=", FK_NUM, "0"}} },
  { CAT_CALC, "Maximo e minimo", "extremos de f(x) em [a,b]", 3,
    {{"f(x)=", FK_FUNC, ""}, {"a=", FK_NUM, "-10"}, {"b=", FK_NUM, "10"}} },
  { CAT_CALC, "Tabela de valores", "x de inicio ate fim, com passo", 4,
    {{"f(x)=", FK_FUNC, ""}, {"inicio=", FK_NUM, "0"}, {"fim=", FK_NUM, "5"}, {"passo=", FK_NUM, "1"}} },
  // ---------------- equacoes ----------------
  { CAT_EQ, "Equacao 2o grau", "ax" SQ "+bx+c=0", 3,
    {{"a=", FK_NUM, "1"}, {"b=", FK_NUM, "0"}, {"c=", FK_NUM, "0"}} },
  { CAT_EQ, "Equacao 3o grau", "ax" CUBE "+bx" SQ "+cx+d=0", 4,
    {{"a=", FK_NUM, "1"}, {"b=", FK_NUM, "0"}, {"c=", FK_NUM, "0"}, {"d=", FK_NUM, "0"}} },
  { CAT_EQ, "Sistema 2x2", "a1x+b1y=c1  a2x+b2y=c2", 6,
    {{"a1=", FK_NUM, "1"}, {"b1=", FK_NUM, "0"}, {"c1=", FK_NUM, "0"},
     {"a2=", FK_NUM, "0"}, {"b2=", FK_NUM, "1"}, {"c2=", FK_NUM, "0"}} },
  { CAT_EQ, "Sistema 3x3", "a1x+b1y+c1z=d1 (3 equacoes)", 12,
    {{"a1=", FK_NUM, "1"}, {"b1=", FK_NUM, "0"}, {"c1=", FK_NUM, "0"}, {"d1=", FK_NUM, "0"},
     {"a2=", FK_NUM, "0"}, {"b2=", FK_NUM, "1"}, {"c2=", FK_NUM, "0"}, {"d2=", FK_NUM, "0"},
     {"a3=", FK_NUM, "0"}, {"b3=", FK_NUM, "0"}, {"c3=", FK_NUM, "1"}, {"d3=", FK_NUM, "0"}} },
  // ---------------- geometria analitica ----------------
  { CAT_GEO, "Dois pontos", "A(x1,y1) B(x2,y2): dist, reta..", 4,
    {{"x1=", FK_NUM, "0"}, {"y1=", FK_NUM, "0"}, {"x2=", FK_NUM, "1"}, {"y2=", FK_NUM, "1"}} },
  { CAT_GEO, "Reta: ponto e m", "reta por P(x0,y0) com coef. m", 3,
    {{"x0=", FK_NUM, "0"}, {"y0=", FK_NUM, "0"}, {"m=", FK_NUM, "1"}} },
  { CAT_GEO, "Dist. ponto-reta", "P(x0,y0) e reta ax+by+c=0", 5,
    {{"x0=", FK_NUM, "0"}, {"y0=", FK_NUM, "0"}, {"a=", FK_NUM, "1"}, {"b=", FK_NUM, "1"}, {"c=", FK_NUM, "0"}} },
  { CAT_GEO, "Duas retas", "a1x+b1y+c1=0  a2x+b2y+c2=0", 6,
    {{"a1=", FK_NUM, "1"}, {"b1=", FK_NUM, "-1"}, {"c1=", FK_NUM, "0"},
     {"a2=", FK_NUM, "1"}, {"b2=", FK_NUM, "1"}, {"c2=", FK_NUM, "-2"}} },
  { CAT_GEO, "Circ: centro e raio", "centro C(h,k) e raio r", 3,
    {{"h=", FK_NUM, "0"}, {"k=", FK_NUM, "0"}, {"r=", FK_NUM, "1"}} },
  { CAT_GEO, "Circ: equacao geral", "x" SQ "+y" SQ "+Dx+Ey+F=0", 3,
    {{"D=", FK_NUM, "0"}, {"E=", FK_NUM, "0"}, {"F=", FK_NUM, "-1"}} },
  { CAT_GEO, "Circ: por 3 pontos", "A(x1,y1) B(x2,y2) C(x3,y3)", 6,
    {{"x1=", FK_NUM, "1"}, {"y1=", FK_NUM, "0"}, {"x2=", FK_NUM, "0"}, {"y2=", FK_NUM, "1"},
     {"x3=", FK_NUM, "-1"}, {"y3=", FK_NUM, "0"}} },
  { CAT_GEO, "Reta e circunf.", "reta ax+by+c=0, circ. (h,k) r", 6,
    {{"a=", FK_NUM, "0"}, {"b=", FK_NUM, "1"}, {"c=", FK_NUM, "0"},
     {"h=", FK_NUM, "0"}, {"k=", FK_NUM, "0"}, {"r=", FK_NUM, "1"}} },
  { CAT_GEO, "Triangulo 3 pontos", "A(x1,y1) B(x2,y2) C(x3,y3)", 6,
    {{"x1=", FK_NUM, "0"}, {"y1=", FK_NUM, "0"}, {"x2=", FK_NUM, "4"}, {"y2=", FK_NUM, "0"},
     {"x3=", FK_NUM, "0"}, {"y3=", FK_NUM, "3"}} },
};
const int APP_COUNT = sizeof(APPS) / sizeof(APPS[0]);

// ==================================================================
//  Formatacao
// ==================================================================
static CalcState fmtState() {
  CalcState s; memset(&s, 0, sizeof s);
  s.dmode = DM_NORM; s.dnum = 2; s.angle = ANG_RAD;
  return s;
}

// arredonda para 'sig' algarismos significativos e "cola" em inteiros
static double cleanv(double v, int sig = 10) {
  if (!isfinite(v) || v == 0) return v;
  double r = nearbyint(v);
  if (fabs(v - r) < 1e-9 * (fabs(v) > 1 ? fabs(v) : 1)) return r == 0 ? 0 : r;
  char b[40]; snprintf(b, sizeof b, "%.*e", sig - 1, v);
  return strtod(b, nullptr);
}

std::string num(double v) {
  if (isnan(v)) return "indefinido";
  if (isinf(v)) return v > 0 ? "infinito" : "-infinito";
  char b[48];
  CalcState s = fmtState();
  fmtNumber(cleanv(v), s, b, sizeof b);
  return b;
}

static long gcdl(long a, long b) { a = labs(a); b = labs(b); while (b) { long t = a % b; a = b; b = t; } return a; }

static bool ratApprox(double x, long maxDen, long& p, long& q) {
  double ax = fabs(x);
  if (ax > 1e9) return false;
  long h0 = 0, h1 = 1, k0 = 1, k1 = 0;
  double r = ax;
  for (int it = 0; it < 40; it++) {
    double a = floor(r);
    if (a > 1e9) return false;
    long ai = (long)a;
    long h2 = ai * h1 + h0, k2 = ai * k1 + k0;
    if (k2 > maxDen) return false;
    h0 = h1; h1 = h2; k0 = k1; k1 = k2;
    if (fabs((double)h1 / k1 - ax) <= 1e-9 * (ax > 1 ? ax : 1)) { p = x < 0 ? -h1 : h1; q = k1; return true; }
    double f = r - a;
    if (f < 1e-12) return false;
    r = 1 / f;
  }
  return false;
}

std::string nice(double v) {
  if (!isfinite(v) || v == 0) return "";
  if (fabs(v - nearbyint(v)) < 1e-9 * (fabs(v) > 1 ? fabs(v) : 1)) return "";
  char b[64];
  long p, q;
  if (ratApprox(v, 1000, p, q) && q > 1) { snprintf(b, sizeof b, "%ld/%ld", p, q); return b; }
  // raiz: v = s * k*sqrt(m)/d
  if (ratApprox(v * v, 100, p, q) && p > 0 && (double)p * q < 1e6) {
    long n = p * q, k = 1, m = n;
    for (long f = 2; f * f <= m; f++) while (m % (f * f) == 0) { m /= f * f; k *= f; }
    if (m > 1) {
      long d = q, g = gcdl(k, d); k /= g; d /= g;
      std::string s = v < 0 ? "-" : "";
      if (k != 1) s += std::to_string(k);
      s += RT; s += std::to_string(m);
      if (d != 1) s += "/" + std::to_string(d);
      return s;
    }
  }
  if (ratApprox(v / M_PI, 12, p, q) && labs(p) <= 100) {
    std::string s = p < 0 ? "-" : "";
    if (labs(p) != 1) s += std::to_string(labs(p));
    s += PI_;
    if (q != 1) s += "/" + std::to_string(q);
    return s;
  }
  return "";
}

// "valor" ou "valor = forma exata"
static std::string numN(double v) {
  std::string s = num(v), n = nice(v);
  return n.empty() ? s : s + " = " + n;
}

// termo de equacao: coef*var com sinal ("+ 2x", "- x", "3y")
static void term(std::string& s, double c, const char* var) {
  c = cleanv(c);
  if (c == 0) return;
  bool first = s.empty();
  if (!first) s += c < 0 ? " - " : " + ";
  else if (c < 0) s += "-";
  double a = fabs(c);
  if (!(a == 1 && *var)) s += num(a);
  s += var;
}
static std::string linear(const double* c, const char* const* vars, int n) {
  std::string s;
  for (int i = 0; i < n; i++) term(s, c[i], vars[i]);
  return s.empty() ? "0" : s;
}
// reta y = m x + n
static std::string slopeForm(double m, double n) {
  double c[2] = {m, n}; const char* v[2] = {"x", ""};
  return "y = " + linear(c, v, 2);
}
// reta ax + by + c = 0, com coeficientes inteiros simplificados quando possivel
static std::string generalLine(double a, double b, double c) {
  a = cleanv(a); b = cleanv(b); c = cleanv(c);
  if (a == nearbyint(a) && b == nearbyint(b) && c == nearbyint(c) && fabs(a) < 1e9 && fabs(b) < 1e9 && fabs(c) < 1e9) {
    long g = gcdl(gcdl((long)a, (long)b), (long)c);
    if (g > 1) { a /= g; b /= g; c /= g; }
  }
  if (a < 0 || (a == 0 && b < 0)) { a = -a; b = -b; c = -c; }
  double k[3] = {a, b, c}; const char* v[3] = {"x", "y", ""};
  return linear(k, v, 3) + " = 0";
}
static std::string point(double x, double y) { return "(" + num(x) + ", " + num(y) + ")"; }

// ==================================================================
//  Expressoes
// ==================================================================
Expr textToExpr(const char* s) {
  Expr e;
  for (; *s; s++) {
    if (*s >= '0' && *s <= '9') e.push_back(T_D0 + (*s - '0'));
    else if (*s == '.') e.push_back(T_DOT);
    else if (*s == '-') e.push_back(e.empty() ? T_NEG : T_SUB);
    else if (*s == 'X') e.push_back(T_VX);
  }
  return e;
}

std::string exprToLcd(const Expr& e) {
  std::string s;
  for (uint8_t t : e) s += tokText(t);
  return s;
}

struct FnCtx { const Expr* e; CalcState st; int calls; };
static bool fnEval(void* c, double x, double& y) {
  FnCtx* f = (FnCtx*)c;
  f->calls++;
  f->st.vars[V_X] = x;
  EvalResult r = calcEval(f->e->data(), (int)f->e->size(), f->st);
  if (r.err != E_OK || !isfinite(r.v)) return false;
  y = r.v;
  return true;
}

// ==================================================================
//  Algoritmos numericos
// ==================================================================
bool derivative(const Fn& f, double x, double& d1, double& d2) {
  double h = 1e-3 * (fabs(x) > 1 ? fabs(x) : 1);
  double fm2, fm1, f0, fp1, fp2;
  if (!f(x - 2 * h, fm2) || !f(x - h, fm1) || !f(x, f0) || !f(x + h, fp1) || !f(x + 2 * h, fp2)) return false;
  d1 = (fm2 - 8 * fm1 + 8 * fp1 - fp2) / (12 * h);
  d2 = (-fm2 + 16 * fm1 - 30 * f0 + 16 * fp1 - fp2) / (12 * h * h);
  return isfinite(d1) && isfinite(d2);
}

struct SimpCtx { const Fn* f; bool ok; int evals; };
static double simpsonRec(SimpCtx& c, double a, double b, double fa, double fm, double fb, double whole, double eps, int depth) {
  double m = (a + b) / 2, lm = (a + m) / 2, rm = (m + b) / 2;
  double flm, frm;
  c.evals += 2;
  if (!(*c.f)(lm, flm) || !(*c.f)(rm, frm)) { c.ok = false; return 0; }
  double left = (m - a) / 6 * (fa + 4 * flm + fm);
  double right = (b - m) / 6 * (fm + 4 * frm + fb);
  double diff = left + right - whole;
  if (depth <= 0 || c.evals > 40000 || fabs(diff) <= 15 * eps) return left + right + diff / 15;
  return simpsonRec(c, a, m, fa, flm, fm, left, eps / 2, depth - 1) +
         simpsonRec(c, m, b, fm, frm, fb, right, eps / 2, depth - 1);
}

bool integral(const Fn& f, double a, double b, double& r) {
  if (a == b) { r = 0; return true; }
  if (a > b) { bool ok = integral(f, b, a, r); r = -r; return ok; }
  double ea = a, eb = b, fa, fb, fm;
  // ponta com singularidade removivel/integravel: afasta um pouquinho
  if (!f(ea, fa)) { ea = a + (b - a) * 1e-9; if (!f(ea, fa)) return false; }
  if (!f(eb, fb)) { eb = b - (b - a) * 1e-9; if (!f(eb, fb)) return false; }
  // divide em 8 partes (funcoes oscilantes)
  double total = 0;
  const int N = 8;
  double xs = ea, fxs = fa;
  for (int i = 1; i <= N; i++) {
    double xe = (i == N) ? eb : ea + (eb - ea) * i / N, fxe;
    if (i == N) fxe = fb; else if (!f(xe, fxe)) return false;
    double xm = (xs + xe) / 2;
    if (!f(xm, fm)) return false;
    SimpCtx c{&f, true, 0};
    double whole = (xe - xs) / 6 * (fxs + 4 * fm + fxe);
    double part = simpsonRec(c, xs, xe, fxs, fm, fxe, whole, 1e-11 * (fabs(whole) > 1 ? fabs(whole) : 1), 22);
    if (!c.ok) return false;
    total += part;
    xs = xe; fxs = fxe;
  }
  r = total;
  return isfinite(r);
}

int roots(const Fn& f, double a, double b, double* out, int maxOut) {
  if (a > b) { double t = a; a = b; b = t; }
  const int N = 400;
  static double xs[N + 1], ys[N + 1]; static bool ok[N + 1];
  double scale = 1;
  for (int i = 0; i <= N; i++) {
    xs[i] = a + (b - a) * i / N;
    ok[i] = f(xs[i], ys[i]);
    if (ok[i] && fabs(ys[i]) > scale) scale = fabs(ys[i]);
  }
  int n = 0;
  auto add = [&](double r) {
    r = cleanv(r, 10);
    for (int k = 0; k < n; k++) if (fabs(out[k] - r) <= (b - a) * 1e-7) return;
    if (n < maxOut) out[n++] = r;
  };
  for (int i = 0; i <= N && n < maxOut; i++) {
    if (!ok[i]) continue;
    if (ys[i] == 0) { add(xs[i]); continue; }
    if (i < N && ok[i + 1] && ys[i + 1] != 0 && (ys[i] < 0) != (ys[i + 1] < 0)) {
      double lo = xs[i], hi = xs[i + 1], flo = ys[i], fm = 0, m = lo;
      bool good = true;
      for (int it = 0; it < 80; it++) {
        m = (lo + hi) / 2;
        if (!f(m, fm)) { good = false; break; }
        if (fm == 0) break;
        if ((fm < 0) == (flo < 0)) { lo = m; flo = fm; } else hi = m;
      }
      // troca de sinal por polo (ex.: 1/x, tan) nao e raiz
      if (good && fabs(fm) <= 1e-6 * (fabs(ys[i]) + fabs(ys[i + 1]) + 1e-300) + 1e-12) add(m);
      continue;
    }
    // raiz dupla (encosta no zero sem trocar de sinal)
    if (i > 0 && i < N && ok[i - 1] && ok[i + 1] && fabs(ys[i]) < fabs(ys[i - 1]) && fabs(ys[i]) <= fabs(ys[i + 1]) &&
        (ys[i] < 0) == (ys[i - 1] < 0) && (ys[i] < 0) == (ys[i + 1] < 0)) {
      double lo = xs[i - 1], hi = xs[i + 1];
      const double g = 0.6180339887498949;
      double c = hi - g * (hi - lo), d = lo + g * (hi - lo), fc, fd;
      if (!f(c, fc) || !f(d, fd)) continue;
      fc = fabs(fc); fd = fabs(fd);
      for (int it = 0; it < 100; it++) {
        if (fc < fd) { hi = d; d = c; fd = fc; c = hi - g * (hi - lo); if (!f(c, fc)) break; fc = fabs(fc); }
        else { lo = c; c = d; fc = fd; d = lo + g * (hi - lo); if (!f(d, fd)) break; fd = fabs(fd); }
      }
      double x = (lo + hi) / 2, fx;
      if (f(x, fx) && fabs(fx) <= 1e-10 * scale) add(cleanv(x, 7));
    }
  }
  // ordena
  for (int i = 1; i < n; i++) for (int j = i; j > 0 && out[j - 1] > out[j]; j--) { double t = out[j]; out[j] = out[j - 1]; out[j - 1] = t; }
  return n;
}

// limite lateral por extrapolacao de Richardson; infSign != 0 se diverge para +-infinito
static bool oneSided(const Fn& f, double a, int dir, bool atInf, double& L, int& infSign) {
  infSign = 0;
  auto at = [&](double h, double& y) { return f(atInf ? dir / h : a + dir * h, y); };
  double big1, big2;
  if (at(1e-6, big1) && at(1e-9, big2) && fabs(big2) > 1e8 && fabs(big2) > 100 * fabs(big1) && (big1 < 0) == (big2 < 0)) {
    infSign = big2 > 0 ? 1 : -1; return true;
  }
  const int K = 8;
  double T[K][4];
  double h0 = atInf ? 1e-3 : 1e-3 * (fabs(a) > 1 ? fabs(a) : 1);
  for (int k = 0; k < K; k++) {
    double h = h0 / (1 << k);
    if (!at(h, T[k][0])) return false;
    for (int j = 1; j < 4 && j <= k; j++) T[k][j] = T[k][j - 1] + (T[k][j - 1] - T[k - 1][j - 1]) / ((1 << j) - 1);
  }
  L = T[K - 1][3];
  double err = fabs(T[K - 1][3] - T[K - 2][3]);
  if (err > 1e-5 * (fabs(L) > 1 ? fabs(L) : 1)) return false;
  L = cleanv(L, 8);
  return true;
}

bool limit(const Fn& f, double a, double& left, double& right, bool& leftOk, bool& rightOk) {
  bool atInf = fabs(a) >= 1e99;
  int sL = 0, sR = 0;
  if (atInf) {
    int dir = a > 0 ? 1 : -1;
    rightOk = oneSided(f, a, dir, true, right, sR);
    if (rightOk && sR) right = sR * INFINITY;
    left = right; leftOk = rightOk;
    return rightOk;
  }
  leftOk = oneSided(f, a, -1, false, left, sL);
  rightOk = oneSided(f, a, +1, false, right, sR);
  if (leftOk && sL) left = sL * INFINITY;
  if (rightOk && sR) right = sR * INFINITY;
  return leftOk && rightOk;
}

int extrema(const Fn& f, double a, double b, double* xs, double* ys, int* type, int maxOut) {
  if (a > b) { double t = a; a = b; b = t; }
  const int N = 400;
  static double X[N + 1], Y[N + 1]; static bool ok[N + 1];
  for (int i = 0; i <= N; i++) { X[i] = a + (b - a) * i / N; ok[i] = f(X[i], Y[i]); }
  int n = 0;
  for (int i = 1; i < N && n < maxOut; i++) {
    if (!ok[i - 1] || !ok[i] || !ok[i + 1]) continue;
    int t = 0;
    if (Y[i] > Y[i - 1] && Y[i] >= Y[i + 1]) t = 1;
    else if (Y[i] < Y[i - 1] && Y[i] <= Y[i + 1]) t = -1;
    if (!t) continue;
    // secao aurea no intervalo [X[i-1], X[i+1]]
    double lo = X[i - 1], hi = X[i + 1];
    const double g = 0.6180339887498949;
    double c = hi - g * (hi - lo), d = lo + g * (hi - lo), fc, fd;
    if (!f(c, fc) || !f(d, fd)) continue;
    for (int it = 0; it < 90; it++) {
      if ((t > 0) ? (fc > fd) : (fc < fd)) { hi = d; d = c; fd = fc; c = hi - g * (hi - lo); if (!f(c, fc)) break; }
      else { lo = c; c = d; fc = fd; d = lo + g * (hi - lo); if (!f(d, fd)) break; }
    }
    double x = (lo + hi) / 2;
    // refina com a derivada (troca de sinal de f')
    double l2 = X[i - 1], h2 = X[i + 1], d1l, d2l, d1h, d2h;
    if (derivative(f, l2, d1l, d2l) && derivative(f, h2, d1h, d2h) && (d1l < 0) != (d1h < 0)) {
      for (int it = 0; it < 60; it++) {
        double m = (l2 + h2) / 2, dm, dd;
        if (!derivative(f, m, dm, dd)) break;
        if ((dm < 0) == (d1l < 0)) l2 = m; else h2 = m;
      }
      double xr = (l2 + h2) / 2;
      if (fabs(xr - x) < (X[1] - X[0])) x = xr;
    }
    double y;
    if (!f(x, y)) continue;
    xs[n] = cleanv(x, 9); ys[n] = cleanv(y, 10); type[n] = t; n++;
  }
  return n;
}

void cubic(double a, double b, double c, double d, double re[3], double im[3]) {
  double B = b / a, C = c / a, D = d / a;
  auto P = [&](double x) { return ((x + B) * x + C) * x + D; };
  auto dP = [&](double x) { return (3 * x + 2 * B) * x + C; };
  double p = C - B * B / 3, q = 2 * B * B * B / 27 - B * C / 3 + D;
  double disc = q * q / 4 + p * p * p / 27;
  double r1;
  if (disc > 0) {
    double s = sqrt(disc);
    r1 = cbrt(-q / 2 + s) + cbrt(-q / 2 - s) - B / 3;
  } else if (p == 0) {
    r1 = -B / 3 + cbrt(-q);
  } else {
    double m = 2 * sqrt(-p / 3);
    double th = acos(fmax(-1.0, fmin(1.0, 3 * q / (p * m)))) / 3;
    r1 = m * cos(th) - B / 3;
  }
  for (int it = 0; it < 4; it++) { double dp = dP(r1); if (dp == 0) break; r1 -= P(r1) / dp; }
  // deflaciona: x^2 + e x + f
  double e = B + r1, f = C + r1 * e;
  double dd = e * e - 4 * f;
  re[0] = r1; im[0] = 0;
  if (dd >= 0) {
    double s = sqrt(dd);
    double q2 = -0.5 * (e + (e >= 0 ? s : -s));
    double x2 = q2, x3 = q2 != 0 ? f / q2 : 0;
    if (q2 == 0) x2 = x3 = 0;
    for (int it = 0; it < 3; it++) { double dp = dP(x2); if (dp != 0) x2 -= P(x2) / dp; dp = dP(x3); if (dp != 0) x3 -= P(x3) / dp; }
    re[1] = x2; re[2] = x3; im[1] = im[2] = 0;
  } else {
    re[1] = re[2] = -e / 2;
    im[1] = sqrt(-dd) / 2; im[2] = -im[1];
  }
  // ordena as reais
  if (im[1] == 0) {
    for (int i = 1; i < 3; i++) for (int j = i; j > 0 && re[j - 1] > re[j]; j--) { double t = re[j]; re[j] = re[j - 1]; re[j - 1] = t; }
  }
}

int solveLinear(int n, double A[3][4], double x[3]) {
  double scale = 0;
  for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) scale = fmax(scale, fabs(A[i][j]));
  double eps = 1e-11 * (scale > 0 ? scale : 1);
  int row = 0;
  int pivCol[3] = {-1, -1, -1};
  for (int col = 0; col < n && row < n; col++) {
    int best = row;
    for (int i = row + 1; i < n; i++) if (fabs(A[i][col]) > fabs(A[best][col])) best = i;
    if (fabs(A[best][col]) < eps) continue;
    for (int j = 0; j <= n; j++) { double t = A[row][j]; A[row][j] = A[best][j]; A[best][j] = t; }
    for (int i = 0; i < n; i++) {
      if (i == row) continue;
      double fct = A[i][col] / A[row][col];
      for (int j = col; j <= n; j++) A[i][j] -= fct * A[row][j];
    }
    pivCol[row] = col;
    row++;
  }
  if (row < n) {
    double bscale = 0; for (int i = 0; i < n; i++) bscale = fmax(bscale, fabs(A[i][n]));
    for (int i = row; i < n; i++) if (fabs(A[i][n]) > 1e-9 * (bscale > 1 ? bscale : 1)) return 0;
    return 2;
  }
  for (int i = 0; i < n; i++) x[pivCol[i]] = A[i][n] / A[i][pivCol[i]];
  return 1;
}

// ==================================================================
//  Aplicativos
// ==================================================================
struct Ctx {
  Output& o;
  std::vector<std::string> raw;
  void L(const std::string& s) { raw.push_back(s); }
};

static bool hasTrig(const Expr& e) {
  for (uint8_t t : e) if (t >= T_SIN && t <= T_ATANH) return true;
  return false;
}

static std::string complexStr(double re, double im) {
  re = cleanv(re); im = cleanv(im);
  std::string s = re != 0 ? num(re) : "";
  if (im != 0) {
    if (!s.empty()) s += im < 0 ? " - " : " + ";
    else if (im < 0) s += "-";
    s += (fabs(im) == 1 ? "" : num(fabs(im))) + "i";
  }
  return s.empty() ? "0" : s;
}

bool run(int id, const std::vector<Expr>& fields, const CalcState& stIn, Output& out) {
  out = Output();
  if (id < 0 || id >= APP_COUNT) return false;
  const AppDef& A = APPS[id];
  CalcState st = stIn;
  double v[12] = {0};
  const Expr* fx = nullptr;
  for (int i = 0; i < A.nFields; i++) {
    const Expr& e = fields[i];
    if (e.empty()) { out.errField = i; out.error = std::string("Preencha ") + A.f[i].label; return false; }
    if (A.f[i].kind == FK_FUNC) {
      fx = &e;
      CalcState t = st; t.angle = ANG_RAD; t.vars[V_X] = 0.5;
      EvalResult r = calcEval(e.data(), (int)e.size(), t);
      if (r.err == E_SYNTAX || r.err == E_STACK) { out.errField = i; out.error = std::string("Syntax ERROR em ") + A.f[i].label; return false; }
    } else {
      EvalResult r = calcEval(e.data(), (int)e.size(), st);
      if (r.err != E_OK) {
        out.errField = i;
        out.error = std::string(r.err == E_MATH ? "Math ERROR em " : "Syntax ERROR em ") + A.f[i].label;
        return false;
      }
      v[i] = r.v;
    }
  }
  FnCtx fc{fx, st, 0};
  fc.st.angle = ANG_RAD;
  Fn F{fnEval, &fc};
  std::string fs = fx ? exprToLcd(*fx) : "";
  std::vector<std::string> R;     // linhas logicas
  std::string task;               // enunciado para a IA (LCD; convertido depois)
  auto fail = [&](const std::string& m) { out.error = m; return false; };

  switch (id) {
    case 0: {
      double x0 = v[1], y, d1, d2;
      task = "Para f(x) = " + fs + ", calcule f(x0), f'(x0), f''(x0) e a reta tangente em x0 = " + num(x0) + ".";
      R.push_back("f(x) = " + fs);
      if (!F(x0, y)) return fail("Math ERROR: f(x0) nao existe");
      R.push_back("f(" + num(x0) + ") = " + numN(y));
      if (derivative(F, x0, d1, d2)) {
        d1 = cleanv(d1, 9); d2 = cleanv(d2, 7);
        R.push_back("f'(x0) = " + numN(d1));
        R.push_back("f''(x0) = " + num(d2));
        R.push_back("Tangente: " + slopeForm(d1, cleanv(y - d1 * x0, 9)));
        if (d1 == 0) R.push_back("f'=0: ponto critico");
      } else R.push_back("Derivada nao existe em x0");
      break;
    }
    case 1: {
      double r, ra;
      task = "Calcule a integral definida de " + fs + " dx, de x = " + num(v[1]) + " ate x = " + num(v[2]) + ".";
      R.push_back("Integral de " + num(v[1]) + " a " + num(v[2]));
      R.push_back("de " + fs + " dx");
      if (!integral(F, v[1], v[2], r)) return fail("Math ERROR: f nao e integravel ai");
      R.push_back("= " + numN(cleanv(r, 9)));
      FnCtx fa = fc; struct Abs { static bool f(void* c, double x, double& y) { bool k = fnEval(c, x, y); y = fabs(y); return k; } };
      Fn FA{Abs::f, &fa};
      if (integral(FA, v[1], v[2], ra) && fabs(cleanv(ra, 9) - fabs(cleanv(r, 9))) > 1e-9 * fabs(ra))
        R.push_back("Area (|f|) = " + numN(cleanv(ra, 9)));
      break;
    }
    case 2: {
      double rs[12];
      task = "Encontre as raizes (zeros) de f(x) = " + fs + " no intervalo [" + num(v[1]) + ", " + num(v[2]) + "].";
      R.push_back("f(x) = " + fs);
      int n = roots(F, v[1], v[2], rs, 12);
      if (n == 0) R.push_back("Nenhuma raiz em [" + num(v[1]) + ", " + num(v[2]) + "]");
      for (int i = 0; i < n; i++) R.push_back("x" + std::to_string(i + 1) + " = " + numN(rs[i]));
      if (n == 12) R.push_back("(mostrando as 12 primeiras)");
      break;
    }
    case 3: {
      double l, r; bool lo, ro;
      bool inf = fabs(v[1]) >= 1e99;
      std::string an = inf ? (v[1] > 0 ? "infinito" : "-infinito") : num(v[1]);
      task = "Calcule o limite de f(x) = " + fs + " quando x tende a " + an + ".";
      R.push_back("lim x->" + an);
      R.push_back(fs);
      limit(F, v[1], l, r, lo, ro);
      if (inf) {
        if (ro) R.push_back("= " + numN(r)); else R.push_back("Nao converge (oscila ou cresce devagar)");
      } else {
        R.push_back("Pela esquerda: " + (lo ? numN(l) : std::string("nao converge")));
        R.push_back("Pela direita: " + (ro ? numN(r) : std::string("nao converge")));
        bool same = lo && ro && (l == r || (isfinite(l) && isfinite(r) && fabs(l - r) <= 1e-6 * fmax(1.0, fabs(l))));
        if (same) R.push_back("Limite = " + numN(r));
        else R.push_back("O limite nao existe");
      }
      break;
    }
    case 4: {
      double xs[10], ys[10]; int tp[10];
      task = "Encontre os pontos de maximo e minimo de f(x) = " + fs + " no intervalo [" + num(v[1]) + ", " + num(v[2]) + "].";
      int n = extrema(F, v[1], v[2], xs, ys, tp, 10);
      R.push_back("f(x) = " + fs);
      if (n == 0) R.push_back("Sem max/min local em [a,b]");
      for (int i = 0; i < n; i++) R.push_back(std::string(tp[i] > 0 ? "Max " : "Min ") + point(xs[i], ys[i]));
      // absolutos: extremos locais + pontas
      double a = fmin(v[1], v[2]), b = fmax(v[1], v[2]), ya, yb;
      double bx = NAN, by = -INFINITY, sx = NAN, sy = INFINITY;
      auto cand = [&](double x, double y) { if (y > by) { by = y; bx = x; } if (y < sy) { sy = y; sx = x; } };
      if (F(a, ya)) cand(a, cleanv(ya));
      if (F(b, yb)) cand(b, cleanv(yb));
      for (int i = 0; i < n; i++) cand(xs[i], ys[i]);
      if (isfinite(by)) R.push_back("Max absoluto: " + point(bx, by));
      if (isfinite(sy)) R.push_back("Min absoluto: " + point(sx, sy));
      break;
    }
    case 5: {
      double a = v[1], b = v[2], s = v[3];
      if (s == 0 || (b - a) / s < 0) return fail("Passo invalido");
      int n = (int)floor((b - a) / s + 1e-9) + 1;
      if (n > 200) return fail("Mais de 200 linhas: aumente o passo");
      task = "Monte uma tabela de valores de f(x) = " + fs + " de x = " + num(a) + " ate " + num(b) + " com passo " + num(s) + ".";
      R.push_back("f(x) = " + fs);
      for (int i = 0; i < n; i++) {
        double x = cleanv(a + i * s), y;
        R.push_back("x=" + num(x) + "  f=" + (F(x, y) ? num(y) : std::string("ERRO")));
      }
      break;
    }
    case 6: {
      double a = v[0], b = v[1], c = v[2];
      double k[3] = {a, b, c}; const char* vn[3] = {"x" SQ, "x", ""};
      std::string eq = linear(k, vn, 3) + " = 0";
      task = "Resolva a equacao " + eq + ".";
      R.push_back(eq);
      if (a == 0) {
        if (b == 0) { R.push_back(c == 0 ? "Toda x e solucao" : "Sem solucao"); break; }
        R.push_back("a=0: equacao do 1o grau");
        R.push_back("x = " + numN(cleanv(-c / b)));
        break;
      }
      double D = cleanv(b * b - 4 * a * c);
      R.push_back("Delta = " + num(D));
      if (D >= 0) {
        double s = sqrt(D);
        double q = -0.5 * (b + (b >= 0 ? s : -s));
        double x1 = q / a, x2 = q != 0 ? c / q : 0;
        if (x1 > x2) { double t = x1; x1 = x2; x2 = t; }
        if (D == 0) R.push_back("x1 = x2 = " + numN(cleanv(-b / (2 * a))));
        else { R.push_back("x1 = " + numN(cleanv(x1))); R.push_back("x2 = " + numN(cleanv(x2))); }
      } else {
        double re = -b / (2 * a), im = sqrt(-D) / (2 * fabs(a));
        R.push_back("Sem raizes reais. Complexas:");
        R.push_back("x = " + complexStr(re, im));
        R.push_back("x = " + complexStr(re, -im));
      }
      R.push_back("Vertice " + point(cleanv(-b / (2 * a)), cleanv(-D / (4 * a))));
      R.push_back("Soma = " + numN(cleanv(-b / a)) + "  Produto = " + numN(cleanv(c / a)));
      break;
    }
    case 7: {
      if (v[0] == 0) { out.errField = 0; return fail("a nao pode ser 0"); }
      double k[4] = {v[0], v[1], v[2], v[3]}; const char* vn[4] = {"x" CUBE, "x" SQ, "x", ""};
      std::string eq = linear(k, vn, 4) + " = 0";
      task = "Resolva a equacao do 3o grau " + eq + ".";
      R.push_back(eq);
      double re[3], im[3];
      cubic(v[0], v[1], v[2], v[3], re, im);
      for (int i = 0; i < 3; i++) R.push_back("x" + std::to_string(i + 1) + " = " + (im[i] == 0 ? numN(cleanv(re[i])) : complexStr(re[i], im[i])));
      break;
    }
    case 8: case 9: {
      int n = id == 8 ? 2 : 3;
      double M[3][4], x[3];
      const char* vn[4] = {"x", "y", "z", ""};
      task = "Resolva o sistema linear: ";
      for (int i = 0; i < n; i++) {
        for (int j = 0; j <= n; j++) M[i][j] = v[i * (n + 1) + j];
        std::string e = linear(M[i], vn, n) + " = " + num(M[i][n]);
        R.push_back(e);
        task += e + (i < n - 1 ? "; " : ".");
      }
      double det;
      if (n == 2) det = M[0][0] * M[1][1] - M[0][1] * M[1][0];
      else det = M[0][0] * (M[1][1] * M[2][2] - M[1][2] * M[2][1]) - M[0][1] * (M[1][0] * M[2][2] - M[1][2] * M[2][0]) +
                 M[0][2] * (M[1][0] * M[2][1] - M[1][1] * M[2][0]);
      R.push_back("Determinante = " + num(cleanv(det)));
      int r = solveLinear(n, M, x);
      if (r == 0) R.push_back("Sistema impossivel (SI)");
      else if (r == 2) R.push_back("Possivel e indeterminado (SPI)");
      else for (int i = 0; i < n; i++) R.push_back(std::string(vn[i]) + " = " + numN(cleanv(x[i])));
      break;
    }
    case 10: {
      double x1 = v[0], y1 = v[1], x2 = v[2], y2 = v[3];
      task = "Para os pontos A" + point(x1, y1) + " e B" + point(x2, y2) + ", calcule a distancia, o ponto medio, o coeficiente angular e a equacao da reta AB.";
      if (x1 == x2 && y1 == y2) return fail("Os pontos sao iguais");
      double dx = x2 - x1, dy = y2 - y1;
      R.push_back("d(A,B) = " + numN(cleanv(sqrt(dx * dx + dy * dy))));
      R.push_back("Ponto medio " + point(cleanv((x1 + x2) / 2), cleanv((y1 + y2) / 2)));
      if (dx == 0) R.push_back("Reta vertical: x = " + num(x1));
      else {
        double m = dy / dx;
        R.push_back("m = " + numN(cleanv(m)));
        R.push_back("Reduzida: " + slopeForm(cleanv(m), cleanv(y1 - m * x1)));
      }
      R.push_back("Geral: " + generalLine(y1 - y2, x2 - x1, x1 * y2 - x2 * y1));
      double mx = (x1 + x2) / 2, my = (y1 + y2) / 2;
      R.push_back("Mediatriz: " + generalLine(dx, dy, -(dx * mx + dy * my)));
      break;
    }
    case 11: {
      double x0 = v[0], y0 = v[1], m = v[2];
      task = "Encontre a equacao da reta que passa por P" + point(x0, y0) + " com coeficiente angular m = " + num(m) + ".";
      R.push_back("Reduzida: " + slopeForm(cleanv(m), cleanv(y0 - m * x0)));
      R.push_back("Geral: " + generalLine(m, -1, y0 - m * x0));
      R.push_back("Angulo c/ eixo x = " + num(cleanv(atan(m) * 180 / M_PI)) + DEG);
      if (m != 0) R.push_back("Perpendicular por P: " + slopeForm(cleanv(-1 / m), cleanv(y0 + x0 / m)));
      else R.push_back("Perpendicular por P: x = " + num(x0));
      break;
    }
    case 12: {
      double x0 = v[0], y0 = v[1], a = v[2], b = v[3], c = v[4];
      if (a == 0 && b == 0) return fail("a e b nao podem ser 0");
      task = "Calcule a distancia do ponto P" + point(x0, y0) + " ate a reta " + generalLine(a, b, c) + ".";
      double n2 = a * a + b * b, s = a * x0 + b * y0 + c;
      R.push_back("Reta: " + generalLine(a, b, c));
      R.push_back("d = |ax0+by0+c|/" RT "(a" SQ "+b" SQ ")");
      R.push_back("d = " + numN(cleanv(fabs(s) / sqrt(n2))));
      R.push_back("Pe da perpendicular " + point(cleanv(x0 - a * s / n2), cleanv(y0 - b * s / n2)));
      if (cleanv(s) == 0) R.push_back("P esta sobre a reta");
      break;
    }
    case 13: {
      double a1 = v[0], b1 = v[1], c1 = v[2], a2 = v[3], b2 = v[4], c2 = v[5];
      if ((a1 == 0 && b1 == 0) || (a2 == 0 && b2 == 0)) return fail("Reta invalida (a=b=0)");
      task = "Estude a posicao relativa das retas r: " + generalLine(a1, b1, c1) + " e s: " + generalLine(a2, b2, c2) + ".";
      R.push_back("r: " + generalLine(a1, b1, c1));
      R.push_back("s: " + generalLine(a2, b2, c2));
      double det = cleanv(a1 * b2 - a2 * b1);
      if (det == 0) {
        bool coinc = cleanv(a1 * c2 - a2 * c1) == 0 && cleanv(b1 * c2 - b2 * c1) == 0;
        if (coinc) R.push_back("Retas coincidentes");
        else {
          R.push_back("Retas paralelas");
          // distancia entre paralelas: ponto de r ate s
          double px = b1 != 0 ? 0 : -c1 / a1, py = b1 != 0 ? -c1 / b1 : 0;
          R.push_back("Distancia = " + numN(cleanv(fabs(a2 * px + b2 * py + c2) / sqrt(a2 * a2 + b2 * b2))));
        }
      } else {
        double x = (b1 * c2 - b2 * c1) / det, y = (a2 * c1 - a1 * c2) / det;
        bool perp = cleanv(a1 * a2 + b1 * b2) == 0;
        R.push_back(perp ? "Concorrentes e perpendiculares" : "Retas concorrentes");
        R.push_back("Intersecao " + point(cleanv(x), cleanv(y)));
        double cosT = fabs(a1 * a2 + b1 * b2) / (sqrt(a1 * a1 + b1 * b1) * sqrt(a2 * a2 + b2 * b2));
        R.push_back("Angulo = " + num(cleanv(acos(fmin(1.0, cosT)) * 180 / M_PI)) + DEG);
      }
      break;
    }
    case 14: {
      double h = v[0], k = v[1], r = v[2];
      if (r <= 0) { out.errField = 2; return fail("r precisa ser > 0"); }
      task = "Para a circunferencia de centro C" + point(h, k) + " e raio " + num(r) + ", escreva a equacao reduzida e a geral, comprimento e area.";
      std::string xs = h == 0 ? "x" SQ : "(x" + std::string(h > 0 ? " - " : " + ") + num(fabs(h)) + ")" SQ;
      std::string ys = k == 0 ? "y" SQ : "(y" + std::string(k > 0 ? " - " : " + ") + num(fabs(k)) + ")" SQ;
      R.push_back(xs + " + " + ys + " = " + num(cleanv(r * r)));
      double c[5] = {1, 1, -2 * h, -2 * k, h * h + k * k - r * r}; const char* vn[5] = {"x" SQ, "y" SQ, "x", "y", ""};
      R.push_back("Geral: " + linear(c, vn, 5) + " = 0");
      R.push_back("Comprimento = " + numN(cleanv(2 * M_PI * r)));
      R.push_back("Area = " + numN(cleanv(M_PI * r * r)));
      break;
    }
    case 15: {
      double D = v[0], E = v[1], Fv = v[2];
      double c[5] = {1, 1, D, E, Fv}; const char* vn[5] = {"x" SQ, "y" SQ, "x", "y", ""};
      std::string eq = linear(c, vn, 5) + " = 0";
      task = "Encontre o centro e o raio da circunferencia " + eq + ".";
      R.push_back(eq);
      double h = -D / 2, k = -E / 2, r2 = cleanv(h * h + k * k - Fv);
      R.push_back("Centro " + point(cleanv(h), cleanv(k)));
      R.push_back("r" SQ " = " + num(r2));
      if (r2 > 0) R.push_back("Raio = " + numN(cleanv(sqrt(r2))));
      else if (r2 == 0) R.push_back("r=0: e so um ponto");
      else R.push_back("r" SQ "<0: nao e circunferencia");
      break;
    }
    case 16: {
      double x1 = v[0], y1 = v[1], x2 = v[2], y2 = v[3], x3 = v[4], y3 = v[5];
      task = "Encontre a circunferencia que passa por A" + point(x1, y1) + ", B" + point(x2, y2) + " e C" + point(x3, y3) + ".";
      // x^2+y^2+Dx+Ey+F=0 -> D x + E y + F = -(x^2+y^2)
      double M[3][4] = {{x1, y1, 1, -(x1 * x1 + y1 * y1)}, {x2, y2, 1, -(x2 * x2 + y2 * y2)}, {x3, y3, 1, -(x3 * x3 + y3 * y3)}}, s[3];
      if (solveLinear(3, M, s) != 1) return fail("Pontos alinhados (sem circ.)");
      double h = -s[0] / 2, k = -s[1] / 2, r2 = h * h + k * k - s[2];
      R.push_back("Centro " + point(cleanv(h), cleanv(k)));
      R.push_back("Raio = " + numN(cleanv(sqrt(r2))));
      double c[5] = {1, 1, s[0], s[1], s[2]}; const char* vn[5] = {"x" SQ, "y" SQ, "x", "y", ""};
      R.push_back(linear(c, vn, 5) + " = 0");
      break;
    }
    case 17: {
      double a = v[0], b = v[1], c = v[2], h = v[3], k = v[4], r = v[5];
      if (a == 0 && b == 0) return fail("Reta invalida (a=b=0)");
      if (r <= 0) { out.errField = 5; return fail("r precisa ser > 0"); }
      task = "Estude a posicao da reta " + generalLine(a, b, c) + " em relacao a circunferencia de centro " + point(h, k) + " e raio " + num(r) + " e ache os pontos de intersecao.";
      double n = sqrt(a * a + b * b), s = a * h + b * k + c, d = fabs(s) / n;
      R.push_back("d(centro, reta) = " + numN(cleanv(d)));
      double dc = cleanv(d - r);
      if (dc > 0) { R.push_back("d > r: reta externa"); break; }
      R.push_back(dc == 0 ? "d = r: reta tangente" : "d < r: reta secante");
      double fx = h - a * s / (n * n), fy = k - b * s / (n * n);   // pe da perpendicular
      double t = dc == 0 ? 0 : sqrt(r * r - d * d) / n;
      double ux = -b, uy = a;
      R.push_back("P1 " + point(cleanv(fx + ux * t), cleanv(fy + uy * t)));
      if (dc != 0) R.push_back("P2 " + point(cleanv(fx - ux * t), cleanv(fy - uy * t)));
      break;
    }
    case 18: {
      double x1 = v[0], y1 = v[1], x2 = v[2], y2 = v[3], x3 = v[4], y3 = v[5];
      task = "Para o triangulo A" + point(x1, y1) + " B" + point(x2, y2) + " C" + point(x3, y3) + ", calcule lados, perimetro, area e angulos.";
      double det = cleanv(x1 * (y2 - y3) + x2 * (y3 - y1) + x3 * (y1 - y2));
      if (det == 0) return fail("Pontos alinhados (det = 0)");
      double ab = hypot(x2 - x1, y2 - y1), bc = hypot(x3 - x2, y3 - y2), ca = hypot(x1 - x3, y1 - y3);
      R.push_back("AB = " + numN(cleanv(ab)));
      R.push_back("BC = " + numN(cleanv(bc)));
      R.push_back("CA = " + numN(cleanv(ca)));
      R.push_back("Perimetro = " + num(cleanv(ab + bc + ca)));
      R.push_back("Area = |det|/2 = " + numN(cleanv(fabs(det) / 2)));
      auto ang = [](double opp, double s1, double s2) { return acos(fmax(-1.0, fmin(1.0, (s1 * s1 + s2 * s2 - opp * opp) / (2 * s1 * s2)))) * 180 / M_PI; };
      R.push_back("Ang A = " + num(cleanv(ang(bc, ab, ca), 9)) + DEG);
      R.push_back("Ang B = " + num(cleanv(ang(ca, ab, bc), 9)) + DEG);
      R.push_back("Ang C = " + num(cleanv(ang(ab, bc, ca), 9)) + DEG);
      R.push_back("Baricentro " + point(cleanv((x1 + x2 + x3) / 3), cleanv((y1 + y2 + y3) / 3)));
      break;
    }
  }
  if (fx && hasTrig(*fx)) R.push_back("(trigonometria em radianos)");

  for (auto& s0 : R) {
    std::vector<std::string> w;
    std::string s = s0;
    size_t c = s.find(": ");
    if (s.size() > 31 && c != std::string::npos && c < 24) {   // "Rotulo:" numa linha, valor na outra
      out.lines.push_back(s.substr(0, c + 1));
      s = s.substr(c + 2);
    }
    wrapText(s, 31, w);
    for (auto& x : w) out.lines.push_back(x);
  }
  std::string res;
  for (auto& s : R) res += s + "\n";
  out.aiPrompt = lcdToUtf8(task) + "\n\nResultados obtidos pela calculadora:\n" + lcdToUtf8(res) +
                 "\nExplique passo a passo como chegar nesses resultados, de forma curta.";
  return true;
}

} // namespace ma
