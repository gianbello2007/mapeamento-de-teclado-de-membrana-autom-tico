// Motor da calculadora: tokens, avaliacao (precedencia estilo fx-82MS) e formatacao.
// Codigo C++ puro (sem Arduino) - pode ser testado no PC.
#pragma once
#include <stdint.h>
#include <stddef.h>

enum Tok : uint8_t {
  T_D0, T_D1, T_D2, T_D3, T_D4, T_D5, T_D6, T_D7, T_D8, T_D9,
  T_DOT, T_EXP, T_NEG,
  T_ADD, T_SUB, T_MUL, T_DIV,
  T_POW, T_XROOT,                       // "^(" e "x√("
  T_SQR, T_CUBE, T_INV, T_FACT, T_PCT,  // pos-fixados
  T_FRAC, T_DMS, T_DEGM, T_RADM, T_GRAM,
  T_LPAR, T_RPAR, T_COMMA,
  T_NPR, T_NCR,
  T_PI, T_E, T_ANS, T_RAN,
  T_VA, T_VB, T_VC, T_VD, T_VE, T_VF, T_VX, T_VY, T_VM,
  // funcoes com "(" embutido
  T_SQRT, T_CBRT, T_LOG, T_LN, T_10X, T_EXPF,
  T_SIN, T_COS, T_TAN, T_ASIN, T_ACOS, T_ATAN,
  T_SINH, T_COSH, T_TANH, T_ASINH, T_ACOSH, T_ATANH,
  T_POL, T_REC,
  T_COUNT
};

enum Angle : uint8_t { ANG_DEG, ANG_RAD, ANG_GRA };
enum DispMode : uint8_t { DM_NORM, DM_FIX, DM_SCI };
enum CalcErr : uint8_t { E_OK, E_SYNTAX, E_MATH, E_STACK };

enum VarIdx { V_A, V_B, V_C, V_D, V_E, V_F, V_X, V_Y, V_M, V_COUNT };

struct CalcState {
  double vars[V_COUNT];
  double ans;
  Angle  angle;
  DispMode dmode;
  uint8_t dnum;      // Fix 0..9, Sci 1..10 (0=10), Norm 1..2
};

const char* tokText(uint8_t t);          // texto exibido para o token
bool        tokIsFunc(uint8_t t);        // abre parentese
bool        tokContinuesAns(uint8_t t);  // apos "=", comeca com Ans (ex.: +, x^2)

struct EvalResult { double v; CalcErr err; int errPos; };
EvalResult  calcEval(const uint8_t* tok, int n, CalcState& st);

// formatacao (saida usa os glifos especiais do font5x7.h)
void fmtNumber(double v, const CalcState& st, char* out, size_t sz);
void fmtEng(double v, int engExp, char* out, size_t sz);   // mantissa x 10^engExp
int  engNaturalExp(double v);
bool fmtFraction(double v, bool mixed, char* out, size_t sz);
void fmtDMS(double v, char* out, size_t sz);
double roundToDisplay(double v, const CalcState& st);

// gerador aleatorio (sobrescrever no ESP32)
extern uint32_t (*calcRandom)();
