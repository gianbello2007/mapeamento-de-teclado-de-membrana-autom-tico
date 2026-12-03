// Teclas fisicas da calculadora (ordem = ordem do mapeamento guiado)
#pragma once
#include <stdint.h>

enum KeyId : uint8_t {
  // linha 0 (topo)
  K_SHIFT, K_ALPHA, K_UP, K_DOWN, K_LEFT, K_RIGHT, K_MODE, K_ON,
  // linha 1
  K_XINV, K_NCR, K_POL, K_XCUBE,
  // linha 2
  K_ABC, K_SQRT, K_XSQR, K_POW, K_LOG, K_LN,
  // linha 3
  K_NEG, K_DMS, K_HYP, K_SIN, K_COS, K_TAN,
  // linha 4
  K_RCL, K_ENG, K_LPAR, K_RPAR, K_COMMA, K_MPLUS,
  // bloco numerico
  K_7, K_8, K_9, K_DEL, K_AC,
  K_4, K_5, K_6, K_MUL, K_DIV,
  K_1, K_2, K_3, K_ADD, K_SUB,
  K_0, K_DOT, K_EXP, K_ANS, K_EQ,
  K_COUNT,       // = 50
  K_NONE = 0xFF
};

// Nome mostrado no display/serial durante o mapeamento
static const char* const KEY_NAMES[K_COUNT] = {
  "SHIFT", "ALPHA", "REPLAY cima", "REPLAY baixo", "REPLAY esq", "REPLAY dir",
  "MODE", "ON",
  "x^-1", "nCr", "Pol(", "x^3",
  "ab/c", "RAIZ", "x^2", "^", "log", "ln",
  "(-)", "o ' \"", "hyp", "sin", "cos", "tan",
  "RCL", "ENG", "(", ")", ",", "M+",
  "7", "8", "9", "DEL", "AC",
  "4", "5", "6", "x (mult)", "/ (div)",
  "1", "2", "3", "+", "-",
  "0", ".", "EXP", "Ans", "="
};
