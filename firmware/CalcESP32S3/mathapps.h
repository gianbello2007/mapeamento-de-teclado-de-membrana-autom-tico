// Aplicativos de matematica do modo oculto (calculo, equacoes, geometria analitica).
// C++ puro (sem Arduino) - testado no PC. Entradas sao expressoes da calculadora (tokens).
#pragma once
#include <stdint.h>
#include <string>
#include <vector>
#include "calc.h"

namespace ma {

enum Cat : uint8_t { CAT_CALC, CAT_EQ, CAT_GEO, CAT_COUNT };
enum FieldKind : uint8_t { FK_FUNC, FK_NUM };   // FK_FUNC = expressao em X (ALPHA + ")" = X)

struct FieldDef { const char* label; FieldKind kind; const char* def; };
struct AppDef {
  Cat cat;
  const char* name;     // nome no menu (5x7, ate 21 col.)
  const char* hint;     // linha de ajuda no topo do formulario (3x5, ate 32 col.)
  uint8_t nFields;
  FieldDef f[12];
};

extern const AppDef APPS[];
extern const int APP_COUNT;
extern const char* const CAT_NAMES[CAT_COUNT];

typedef std::vector<uint8_t> Expr;

struct Output {
  std::vector<std::string> lines;   // texto no conjunto do LCD (cabe em 31 colunas apos wrap)
  std::string aiPrompt;             // pedido em UTF-8 para "Explicar com IA"
  int errField = -1;                // campo com erro (ou -1)
  std::string error;                // mensagem curta (LCD)
};

// converte texto simples ("-2.5", "0") para tokens (valores padrao)
Expr textToExpr(const char* s);
// expressao -> texto para o LCD / para a IA (UTF-8)
std::string exprToLcd(const Expr& e);
// executa o aplicativo 'id' com os campos preenchidos. Retorna false se houve erro de entrada.
bool run(int id, const std::vector<Expr>& fields, const CalcState& st, Output& out);

// ---- algoritmos numericos (expostos para teste) ----
typedef bool (*FnPtr)(void* ctx, double x, double& y);
struct Fn { FnPtr f; void* ctx; bool operator()(double x, double& y) const { return f(ctx, x, y); } };

bool derivative(const Fn& f, double x, double& d1, double& d2);
bool integral(const Fn& f, double a, double b, double& r);
int  roots(const Fn& f, double a, double b, double* out, int maxOut);
bool limit(const Fn& f, double a, double& left, double& right, bool& leftOk, bool& rightOk);
// extremos locais em [a,b]: tipo +1 = maximo, -1 = minimo
int  extrema(const Fn& f, double a, double b, double* xs, double* ys, int* type, int maxOut);
// raizes de a x^3 + b x^2 + c x + d (a != 0): re/im de 3 raizes
void cubic(double a, double b, double c, double d, double re[3], double im[3]);
// Gauss com pivotamento: 1 = solucao unica, 0 = impossivel, 2 = indeterminado
int  solveLinear(int n, double A[3][4], double x[3]);

// numero formatado (10 digitos, Norm1) e forma "bonita" (1/3, 2sqrt2, pi/4) se houver
std::string num(double v);
std::string nice(double v);

} // namespace ma
