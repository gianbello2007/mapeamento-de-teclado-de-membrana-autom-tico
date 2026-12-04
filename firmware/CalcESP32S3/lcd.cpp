#include <Arduino.h>
#include <SPI.h>
#include <string.h>
#include "config.h"
#include "lcd.h"
#include "font5x7.h"
#include "font3x5.h"

namespace lcd {

static uint8_t fb[H / 8][W];
static SPISettings spiCfg(4000000, MSBFIRST, SPI_MODE0);

static void cmd(uint8_t c) {
  digitalWrite(LCD_RS, LOW);
  digitalWrite(LCD_CS, LOW);
  SPI.beginTransaction(spiCfg);
  SPI.transfer(c);
  SPI.endTransaction();
  digitalWrite(LCD_CS, HIGH);
}

void setContrast(uint8_t c) {
  if (c > 63) c = 63;
  cmd(0x81);
  cmd(c);
}

void backlight(bool on) {
#if LCD_BL >= 0
  pinMode(LCD_BL, OUTPUT);
  digitalWrite(LCD_BL, on ? HIGH : LOW);
#else
  (void)on;
#endif
}

void begin(uint8_t contrast) {
  pinMode(LCD_CS, OUTPUT);  digitalWrite(LCD_CS, HIGH);
  pinMode(LCD_RS, OUTPUT);
  pinMode(LCD_RST, OUTPUT);
  SPI.begin(LCD_SCK, -1, LCD_SDA, -1);

  digitalWrite(LCD_RST, LOW);  delay(20);
  digitalWrite(LCD_RST, HIGH); delay(20);

  cmd(0xE2); delay(5);               // reset por software
  cmd(0x2C); delay(5);               // booster on
  cmd(0x2E); delay(5);               // regulador on
  cmd(0x2F); delay(5);               // seguidor on
  cmd(LCD_REG_RATIO);                // contraste grosso
  setContrast(contrast);             // contraste fino
  cmd(LCD_BIAS_CMD);                 // bias
  cmd(LCD_FLIP_Y ? 0xC0 : 0xC8);     // direcao COM
  cmd(LCD_FLIP_X ? 0xA1 : 0xA0);     // direcao SEG
  cmd(0x40);                         // linha inicial 0
  cmd(0xA6);                         // normal (nao invertido)
  cmd(0xA4);                         // mostra RAM
  cmd(0xAF);                         // display ON
  clear();
  flush();
  backlight(true);
}

void sleep() {
  cmd(0xAE);   // display off
  cmd(0xA5);   // all points on => power save no ST7567
  backlight(false);
}

void clear() { memset(fb, 0, sizeof(fb)); }

void flush() {
  for (int p = 0; p < H / 8; p++) {
    uint8_t col = LCD_COL_OFFSET;
    cmd(0xB0 | ((p + LCD_PAGE_OFFSET) & 0x0F));
    cmd(0x10 | (col >> 4));
    cmd(col & 0x0F);
    digitalWrite(LCD_RS, HIGH);
    digitalWrite(LCD_CS, LOW);
    SPI.beginTransaction(spiCfg);
    for (int x = 0; x < W; x++) SPI.transfer(fb[p][x]);
    SPI.endTransaction();
    digitalWrite(LCD_CS, HIGH);
  }
}

void pixel(int x, int y, bool on) {
  if (x < 0 || y < 0 || x >= W || y >= H) return;
  if (on) fb[y >> 3][x] |= (1 << (y & 7));
  else    fb[y >> 3][x] &= ~(1 << (y & 7));
}

void fillRect(int x, int y, int w, int h, bool on) {
  for (int j = y; j < y + h; j++)
    for (int i = x; i < x + w; i++) pixel(i, j, on);
}

void invertRect(int x, int y, int w, int h) {
  for (int j = y; j < y + h; j++)
    for (int i = x; i < x + w; i++) {
      if (i < 0 || j < 0 || i >= W || j >= H) continue;
      fb[j >> 3][i] ^= (1 << (j & 7));
    }
}

static const uint8_t* glyph(uint8_t c) {
  if (c >= 0x20 && c <= 0x7E) return FONT5X7[c - 0x20];
  if (c >= 0x80 && c < 0x80 + FONT_EXTRA_COUNT) return FONT_EXTRA[c - 0x80];
  return FONT5X7['?' - 0x20];
}

int drawChar(int x, int y, uint8_t c, int sx, int sy) {
  const uint8_t* g = glyph(c);
  for (int col = 0; col < 5; col++) {
    uint8_t bits = g[col];
    for (int row = 0; row < 7; row++) {
      if (bits & (1 << row)) {
        for (int a = 0; a < sx; a++)
          for (int b = 0; b < sy; b++)
            pixel(x + col * sx + a, y + row * sy + b, true);
      }
    }
  }
  return x + 6 * sx;
}

int drawText(int x, int y, const char* s, int sx, int sy) {
  while (*s) x = drawChar(x, y, (uint8_t)*s++, sx, sy);
  return x;
}

int drawSmallChar(int x, int y, uint8_t c) {
  const uint8_t* g;
  if (c >= 0x20 && c <= 0x7E) g = FONT3X5[c - 0x20];
  else if (c >= 0x80 && c < 0x80 + sizeof(FONT3X5_EXTRA) / 3) g = FONT3X5_EXTRA[c - 0x80];
  else g = FONT3X5['?' - 0x20];
  for (int col = 0; col < 3; col++)
    for (int row = 0; row < 5; row++)
      if (g[col] & (1 << row)) pixel(x + col, y + row, true);
  return x + 4;
}

int drawSmall(int x, int y, const char* s, int maxChars) {
  while (*s && maxChars-- > 0) x = drawSmallChar(x, y, (uint8_t)*s++);
  return x;
}

int textWidth(const char* s, int sx) { return (int)strlen(s) * 6 * sx; }

void testPattern() {
  clear();
  for (int x = 0; x < W; x++) { pixel(x, 0, true); pixel(x, H - 1, true); }
  for (int y = 0; y < H; y++) { pixel(0, y, true); pixel(W - 1, y, true); }
  drawText(4, 4, "JLX12832G OK");
  drawText(4, 14, "Canto sup. esq.");
  flush();
}

} // namespace lcd
