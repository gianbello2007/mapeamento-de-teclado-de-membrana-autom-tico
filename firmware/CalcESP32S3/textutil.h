// Conversao de texto entre UTF-8 (IA/internet) e o conjunto de caracteres do LCD
// (ASCII + simbolos 0x80..0x91 do font5x7.h/font3x5.h), e quebra de linha.
// C++ puro - testado no PC.
#pragma once
#include <string>
#include <vector>

// UTF-8 -> LCD: tira acentos (a com til -> a), converte pi, raiz, graus, x, etc.,
// e limpa marcacoes de markdown/LaTeX simples (**, ##, `, \( \) ...).
std::string utf8ToLcd(const std::string& in);
// LCD -> UTF-8 (para enviar o texto digitado na calculadora para a IA)
std::string lcdToUtf8(const std::string& in);
// quebra em linhas de no maximo 'cols' caracteres (por palavras; palavras longas sao cortadas)
void wrapText(const std::string& s, int cols, std::vector<std::string>& out);
