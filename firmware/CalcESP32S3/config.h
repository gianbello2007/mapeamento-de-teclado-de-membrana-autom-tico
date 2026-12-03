// =====================================================================
//  CalcESP32S3 - configuracao de pinos
//  Teclado: membrana AL82MS-B-2R (clone fx-82MS), fita de 19 vias
//  Display: JLX12832G-509 (128x32, controlador ST7567, SPI 4 fios)
// =====================================================================
#pragma once

// ---------------- DISPLAY JLX12832G-509 (conector CON2) --------------
//  pino 1 ROM-IN   -> nao ligar
//  pino 2 ROM-OUT  -> nao ligar
//  pino 3 ROM-SCK  -> nao ligar
//  pino 4 ROM-CS   -> 3V3 (mantem a ROM de fontes desabilitada)
//  pino 5 LEDA     -> resistor 100R -> LCD_BL
//  pino 6 VSS      -> GND
//  pino 7 VDD      -> 3V3
//  pino 8 SCK      -> LCD_SCK
//  pino 9 SDA      -> LCD_SDA
//  pino 10 RS      -> LCD_RS   (A0 / D-C)
//  pino 11 RST     -> LCD_RST
//  pino 12 CS      -> LCD_CS
#define LCD_SCK   39
#define LCD_SDA   40
#define LCD_RS    41
#define LCD_RST   42
#define LCD_CS    38
#define LCD_BL    48      // -1 se o LEDA estiver ligado direto no 3V3

// Ajustes finos do display (mude se a imagem aparecer invertida/deslocada)
#define LCD_FLIP_X      0   // 1 = espelha horizontal (A1 em vez de A0)
#define LCD_FLIP_Y      0   // 1 = espelha vertical   (C0 em vez de C8)
#define LCD_COL_OFFSET  0   // alguns paineis usam 4
#define LCD_PAGE_OFFSET 0   // se a imagem sair na metade de baixo, use 4
#define LCD_BIAS_CMD    0xA2 // 0xA2 = 1/9, 0xA3 = 1/7
#define LCD_REG_RATIO   0x23 // 0x20..0x27 (contraste grosso)
#define LCD_CONTRAST_DEFAULT 32 // 0..63 (contraste fino, ajustavel no MODE)

// ---------------- TECLADO (fita de 19 vias) --------------------------
// Numeracao das vias: olhando o LADO DE TRAS da membrana (o lado com o
// texto "AL82MS-B-2R" legivel e a fita para cima), via 1 = mais a
// ESQUERDA, via 19 = mais a DIREITA.
// Todos os pinos abaixo (exceto o 47) sao RTC-capable no ESP32-S3,
// o que permite acordar do deep-sleep pela tecla ON.
#define KB_LINES 19
static const int KB_PINS[KB_LINES] = {
  //  V1  V2  V3  V4  V5  V6  V7  V8  V9  V10
       1,  2,  4,  5,  6,  7,  8,  9, 10, 11,
  // V11 V12 V13 V14 V15 V16 V17 V18 V19
      12, 13, 14, 15, 16, 17, 18, 21, 47
};

// Botao BOOT da placa (GPIO0): segurar 1 s = entrar no modo de mapeamento
// das teclas; durante o mapeamento, toque curto = pular a tecla.
#define BTN_BOOT 0

// Desliga sozinho apos N minutos sem uso
#define AUTO_OFF_MIN 10
