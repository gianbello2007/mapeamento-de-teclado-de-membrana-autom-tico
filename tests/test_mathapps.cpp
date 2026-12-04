// Testes dos aplicativos de matematica (roda no PC)
#include "mathapps.h"
#include "textutil.h"
#include <cmath>
#include <cstdio>
#include <cstring>

static int FAILS = 0;
#define CHECK(c) do { if (!(c)) { printf("FALHOU %s:%d  %s\n", __FILE__, __LINE__, #c); FAILS++; } } while (0)
static bool near(double a, double b, double tol = 1e-7) { return fabs(a - b) <= tol * (fabs(b) > 1 ? fabs(b) : 1); }

using namespace ma;

static Expr E(std::initializer_list<int> t) { Expr e; for (int x : t) e.push_back((uint8_t)x); return e; }
static CalcState S() { CalcState s; memset(&s, 0, sizeof s); s.dmode = DM_NORM; s.dnum = 1; s.angle = ANG_DEG; return s; }

static void dump(const Output& o) { for (auto& l : o.lines) printf("   | %s\n", lcdToUtf8(l).c_str()); }
static bool has(const Output& o, const char* s) {
  for (auto& l : o.lines) if (lcdToUtf8(l).find(s) != std::string::npos) return true;
  return false;
}
static Output runApp(int id, std::vector<Expr> f) {
  Output o; bool ok = run(id, f, S(), o);
  printf("[%s] %s\n", APPS[id].name, ok ? "" : ("ERRO: " + o.error).c_str());
  dump(o);
  return o;
}

static bool fx2(void*, double x, double& y) { y = x * x - 2; return true; }
static bool fsin(void*, double x, double& y) { y = sin(x); return true; }
static bool fsinc(void*, double x, double& y) { if (x == 0) return false; y = sin(x) / x; return true; }
static bool finv(void*, double x, double& y) { if (x == 0) return false; y = 1 / x; return true; }
static bool fcub(void*, double x, double& y) { y = x * x * x - 3 * x; return true; }
static bool fsq(void*, double x, double& y) { y = (x - 1) * (x - 1); return true; }
static bool frat(void*, double x, double& y) { y = (2 * x + 1) / (x + 3); return true; }

int main() {
  // ---- algoritmos ----
  double d1, d2, r;
  CHECK(derivative({fx2, 0}, 3, d1, d2) && near(d1, 6, 1e-9) && near(d2, 2, 1e-5));
  CHECK(integral({fsin, 0}, 0, M_PI, r) && near(r, 2, 1e-9));
  CHECK(integral({fx2, 0}, 0, 3, r) && near(r, 3, 1e-9));
  double rs[10];
  int n = roots({fx2, 0}, -10, 10, rs, 10);
  CHECK(n == 2 && near(rs[0], -sqrt(2.0)) && near(rs[1], sqrt(2.0)));
  n = roots({finv, 0}, -5, 5, rs, 10);       // polo nao e raiz
  CHECK(n == 0);
  n = roots({fsq, 0}, -5, 5, rs, 10);        // raiz dupla
  CHECK(n == 1 && near(rs[0], 1, 1e-6));
  n = roots({fsin, 0}, -1, 10, rs, 10);
  CHECK(n == 4 && near(rs[0], 0, 1e-9) && near(rs[3], 3 * M_PI));
  double l, rr; bool lo, ro;
  CHECK(limit({fsinc, 0}, 0, l, rr, lo, ro) && near(l, 1) && near(rr, 1));
  limit({finv, 0}, 0, l, rr, lo, ro);
  CHECK(lo && ro && std::isinf(l) && l < 0 && std::isinf(rr) && rr > 0);
  CHECK(limit({frat, 0}, 1e99, l, rr, lo, ro) && near(rr, 2, 1e-6));
  double xs[10], ys[10]; int tp[10];
  n = extrema({fcub, 0}, -3, 3, xs, ys, tp, 10);
  CHECK(n == 2 && tp[0] == 1 && near(xs[0], -1, 1e-8) && near(ys[0], 2) && tp[1] == -1 && near(xs[1], 1, 1e-8));
  double re[3], im[3];
  cubic(1, -6, 11, -6, re, im);
  CHECK(near(re[0], 1) && near(re[1], 2) && near(re[2], 3) && im[0] == 0 && im[1] == 0);
  cubic(1, 0, 0, -1, re, im);
  CHECK(near(re[0], 1) && near(re[1], -0.5) && near(fabs(im[1]), sqrt(3.0) / 2));
  cubic(1, -3, 3, -1, re, im);   // (x-1)^3
  CHECK(near(re[0], 1, 1e-4) && near(re[1], 1, 1e-4) && near(re[2], 1, 1e-4));
  double A[3][4] = {{2, 1, -1, 8}, {-3, -1, 2, -11}, {-2, 1, 2, -3}}, x[3];
  CHECK(solveLinear(3, A, x) == 1 && near(x[0], 2) && near(x[1], 3) && near(x[2], -1));
  double B[3][4] = {{1, 1, 2, 0}, {2, 2, 5, 0}, {0, 0, 0, 0}};
  CHECK(solveLinear(2, B, x) == 0);
  double C[3][4] = {{1, 1, 2, 0}, {2, 2, 4, 0}, {0, 0, 0, 0}};
  CHECK(solveLinear(2, C, x) == 2);

  // ---- formatacao ----
  CHECK(lcdToUtf8(nice(sqrt(8.0))) == "2\xE2\x88\x9A" "2");
  CHECK(lcdToUtf8(nice(sqrt(2.0) / 2)) == "\xE2\x88\x9A" "2/2");
  CHECK(nice(1.0 / 3) == "1/3");
  CHECK(lcdToUtf8(nice(M_PI / 4)) == "\xCF\x80/4");
  CHECK(nice(5) == "");
  CHECK(num(2.0000000000001) == "2");

  // ---- aplicativos completos ----
  Expr X2 = E({T_VX, T_SQR});                       // X^2
  Output o;
  o = runApp(0, {X2, E({T_D3})});
  CHECK(has(o, "f'(x0) = 6") && has(o, "y = 6x - 9"));
  o = runApp(1, {X2, E({T_D0}), E({T_D1})});
  CHECK(has(o, "= 1/3"));
  o = runApp(1, {E({T_SIN, T_VX, T_RPAR}), E({T_D0}), E({T_PI})});
  CHECK(has(o, "= 2") && has(o, "radianos"));
  o = runApp(2, {E({T_VX, T_SQR, T_SUB, T_D2}), textToExpr("-10"), textToExpr("10")});
  CHECK(has(o, "x1 = -1.414213562 = -\xE2\x88\x9A" "2"));
  o = runApp(3, {E({T_SIN, T_VX, T_RPAR, T_DIV, T_VX}), textToExpr("0")});
  CHECK(has(o, "Limite = 1"));
  o = runApp(3, {E({T_D1, T_DIV, T_VX}), textToExpr("0")});
  CHECK(has(o, "nao existe"));
  o = runApp(3, {E({T_LPAR, T_D2, T_VX, T_ADD, T_D1, T_RPAR, T_DIV, T_LPAR, T_VX, T_ADD, T_D3, T_RPAR}),
                 E({T_D1, T_EXP, T_D9, T_D9})});
  CHECK(has(o, "= 2"));
  o = runApp(4, {E({T_VX, T_CUBE, T_SUB, T_D3, T_VX}), textToExpr("-3"), textToExpr("3")});
  CHECK(has(o, "Max (-1, 2)") && has(o, "Min (1, -2)") && has(o, "Max absoluto: (3, 18)"));
  o = runApp(5, {X2, textToExpr("0"), textToExpr("3"), textToExpr("1")});
  CHECK(o.lines.size() == 5 && has(o, "x=3  f=9"));
  o = runApp(6, {textToExpr("1"), textToExpr("-5"), textToExpr("6")});
  CHECK(has(o, "Delta = 1") && has(o, "x1 = 2") && has(o, "x2 = 3"));
  o = runApp(6, {textToExpr("1"), textToExpr("2"), textToExpr("5")});
  CHECK(has(o, "x = -1 + 2i") && has(o, "x = -1 - 2i"));
  o = runApp(7, {textToExpr("1"), textToExpr("-6"), textToExpr("11"), textToExpr("-6")});
  CHECK(has(o, "x1 = 1") && has(o, "x3 = 3"));
  o = runApp(8, {textToExpr("1"), textToExpr("1"), textToExpr("10"), textToExpr("1"), textToExpr("-1"), textToExpr("2")});
  CHECK(has(o, "x = 6") && has(o, "y = 4"));
  o = runApp(9, {textToExpr("2"), textToExpr("1"), textToExpr("-1"), textToExpr("8"),
                 textToExpr("-3"), textToExpr("-1"), textToExpr("2"), textToExpr("-11"),
                 textToExpr("-2"), textToExpr("1"), textToExpr("2"), textToExpr("-3")});
  CHECK(has(o, "x = 2") && has(o, "y = 3") && has(o, "z = -1"));
  o = runApp(10, {textToExpr("1"), textToExpr("2"), textToExpr("3"), textToExpr("6")});
  CHECK(has(o, "d(A,B) = 4.472135955 = 2\xE2\x88\x9A" "5") && has(o, "y = 2x") && has(o, "2x - y = 0"));
  o = runApp(11, {textToExpr("1"), textToExpr("2"), textToExpr("3")});
  CHECK(has(o, "y = 3x - 1"));
  o = runApp(12, {textToExpr("0"), textToExpr("0"), textToExpr("3"), textToExpr("4"), textToExpr("-10")});
  CHECK(has(o, "d = 2"));
  o = runApp(13, {textToExpr("1"), textToExpr("-1"), textToExpr("0"), textToExpr("1"), textToExpr("1"), textToExpr("-2")});
  CHECK(has(o, "perpendiculares") && has(o, "(1, 1)") && has(o, "90"));
  o = runApp(14, {textToExpr("2"), textToExpr("-3"), textToExpr("5")});
  CHECK(has(o, "(x - 2)\xC2\xB2 + (y + 3)\xC2\xB2 = 25") && has(o, "x\xC2\xB2 + y\xC2\xB2 - 4x + 6y - 12 = 0"));
  o = runApp(15, {textToExpr("-4"), textToExpr("6"), textToExpr("-12")});
  CHECK(has(o, "Centro (2, -3)") && has(o, "Raio = 5"));
  o = runApp(16, {textToExpr("1"), textToExpr("0"), textToExpr("0"), textToExpr("1"), textToExpr("-1"), textToExpr("0")});
  CHECK(has(o, "Centro (0, 0)") && has(o, "Raio = 1"));
  o = runApp(17, {textToExpr("0"), textToExpr("1"), textToExpr("0"), textToExpr("0"), textToExpr("0"), textToExpr("1")});
  CHECK(has(o, "secante") && has(o, "(-1, 0)") && has(o, "(1, 0)"));
  o = runApp(18, {textToExpr("0"), textToExpr("0"), textToExpr("4"), textToExpr("0"), textToExpr("0"), textToExpr("3")});
  CHECK(has(o, "BC = 5") && has(o, "Area = |det|/2 = 6") && has(o, "Ang A = 90"));
  o = runApp(6, {Expr(), textToExpr("1"), textToExpr("1")});
  CHECK(o.errField == 0);
  for (auto& l : o.lines) CHECK(l.size() <= 31);

  printf("\nprompt exemplo:\n%s\n", runApp(1, {X2, E({T_D0}), E({T_D1})}).aiPrompt.c_str());
  printf("\nFAILS=%d\n", FAILS);
  return FAILS ? 1 : 0;
}
