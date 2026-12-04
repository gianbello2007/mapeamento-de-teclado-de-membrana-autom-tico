// Driver minimo do JLX12832G (ST7567) com framebuffer 128x32
#pragma once
#include <stdint.h>

namespace lcd {
  const int W = 128, H = 32;
  void begin(uint8_t contrast);
  void setContrast(uint8_t c);          // 0..63
  void backlight(bool on);
  void sleep();                          // display off + power save
  void clear();
  void flush();                          // envia framebuffer
  void pixel(int x, int y, bool on);
  void fillRect(int x, int y, int w, int h, bool on);
  void invertRect(int x, int y, int w, int h);
  // desenha caractere/texto 5x7 com escala sx,sy. Retorna x final.
  int  drawChar(int x, int y, uint8_t c, int sx = 1, int sy = 1);
  int  drawText(int x, int y, const char* s, int sx = 1, int sy = 1);
  int  textWidth(const char* s, int sx = 1);
  // fonte pequena 3x5 (avanco 4 px, linha de 6 px): 32 colunas x 5 linhas
  int  drawSmallChar(int x, int y, uint8_t c);
  int  drawSmall(int x, int y, const char* s, int maxChars = 999);
  void testPattern();
}
