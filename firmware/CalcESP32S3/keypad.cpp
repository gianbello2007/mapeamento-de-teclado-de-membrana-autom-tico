#include <Arduino.h>
#include <Preferences.h>
#include "driver/gpio.h"
#include "driver/rtc_io.h"
#include "soc/soc.h"
#include "soc/gpio_reg.h"
#include "config.h"
#include "keypad.h"
#include "console.h"
#include "lcd.h"

namespace kb {

static uint16_t keyMap[K_COUNT];     // par de vias (i<<8 | j) para cada tecla
static uint32_t excluded = 0;        // vias em curto com outra em repouso (ignoradas)
static bool     mapLoaded = false;

static inline uint16_t mk(int i, int j) { return (uint16_t)((i << 8) | j); }
static inline int pa(uint16_t c) { return c >> 8; }
static inline int pb(uint16_t c) { return c & 0xFF; }

static inline uint64_t readAll() {
  return (uint64_t)REG_READ(GPIO_IN_REG) | ((uint64_t)REG_READ(GPIO_IN1_REG) << 32);
}

static void setupPins() {
  for (int i = 0; i < KB_LINES; i++) {
    gpio_num_t p = (gpio_num_t)KB_PINS[i];
    gpio_hold_dis(p);
    if (rtc_gpio_is_valid_gpio(p)) { rtc_gpio_hold_dis(p); rtc_gpio_deinit(p); }
    gpio_config_t c = {};
    c.pin_bit_mask = 1ULL << KB_PINS[i];
    c.mode = GPIO_MODE_INPUT_OUTPUT_OD;   // dreno aberto: 0 = puxa p/ GND, 1 = solto
    c.pull_up_en = GPIO_PULLUP_ENABLE;
    c.pull_down_en = GPIO_PULLDOWN_DISABLE;
    c.intr_type = GPIO_INTR_DISABLE;
    gpio_config(&c);
    gpio_set_level(p, 1);
  }
}

static void loadMap() {
  Preferences pr;
  pr.begin("calckb", true);
  size_t n = pr.getBytes("map", keyMap, sizeof(keyMap));
  excluded = pr.getUInt("excl", 0);
  uint8_t ver = pr.getUChar("ver", 0);
  pr.end();
  mapLoaded = (n == sizeof(keyMap) && ver == 1);
  if (!mapLoaded) {
    for (int k = 0; k < K_COUNT; k++) keyMap[k] = NOPAIR;
    excluded = 0;
  }
}

static void saveMap() {
  Preferences pr;
  pr.begin("calckb", false);
  pr.putBytes("map", keyMap, sizeof(keyMap));
  pr.putUInt("excl", excluded);
  pr.putUChar("ver", 1);
  pr.end();
  mapLoaded = true;
}

void begin() { setupPins(); loadMap(); }
bool hasMap() { return mapLoaded; }
uint16_t pairOf(KeyId k) { return k < K_COUNT ? keyMap[k] : NOPAIR; }

int scanPairs(uint16_t* out, int maxOut, bool raw) {
  int n = 0;
  for (int i = 0; i < KB_LINES; i++) {
    if (!raw && (excluded & (1UL << i))) continue;
    gpio_set_level((gpio_num_t)KB_PINS[i], 0);
    delayMicroseconds(12);
    uint64_t in = readAll();
    gpio_set_level((gpio_num_t)KB_PINS[i], 1);
    for (int j = i + 1; j < KB_LINES; j++) {
      if (!raw && (excluded & (1UL << j))) continue;
      if (!((in >> KB_PINS[j]) & 1)) {
        if (n < maxOut) out[n] = mk(i, j);
        n++;
      }
    }
    delayMicroseconds(4);
  }
  return n;
}

static KeyId lookup(uint16_t code) {
  for (int k = 0; k < K_COUNT; k++) if (keyMap[k] == code) return (KeyId)k;
  return K_NONE;
}

bool anyPressed() { uint16_t t[2]; return scanPairs(t, 2) > 0; }

KeyId poll() {
  const uint8_t INVALID = 0xFE;
  static uint8_t lastRaw = K_NONE, cur = K_NONE, stable = 0;
  static uint32_t tPress = 0, tRep = 0;
  static uint16_t lastUnknown = NOPAIR;

  uint16_t pr[4];
  int n = scanPairs(pr, 4);
  uint8_t raw;
  if (n == 0) raw = K_NONE;
  else if (n == 1) {
    raw = lookup(pr[0]);
    if (raw == K_NONE) {                       // par nao mapeado
      raw = INVALID;
      if (pr[0] != lastUnknown) {
        lastUnknown = pr[0];
        Con.printf("[kb] par nao mapeado: V%02d(GPIO%d) + V%02d(GPIO%d)\n",
                      pa(pr[0]) + 1, KB_PINS[pa(pr[0])], pb(pr[0]) + 1, KB_PINS[pb(pr[0])]);
      }
    }
  } else raw = INVALID;                        // 2+ teclas => ignora (fantasma)

  if (raw == lastRaw) { if (stable < 255) stable++; }
  else { lastRaw = raw; stable = 0; }
  if (raw == K_NONE) lastUnknown = NOPAIR;

  uint32_t now = millis();
  if (stable == 3 && raw != cur) {
    cur = raw;
    if (cur < K_COUNT) { tPress = tRep = now; return (KeyId)cur; }
  }
  // auto-repeat para DEL e setas
  if (cur == K_DEL || cur == K_LEFT || cur == K_RIGHT) {
    if (raw == cur && now - tPress > 500 && now - tRep > 110) { tRep = now; return (KeyId)cur; }
  }
  return K_NONE;
}

bool keyPins(KeyId k, int& a, int& b) {
  uint16_t c = pairOf(k);
  if (c == NOPAIR) return false;
  a = KB_PINS[pa(c)];
  b = KB_PINS[pb(c)];
  return true;
}

// ------------------------------------------------------------------
//                     MAPEAMENTO GUIADO
// ------------------------------------------------------------------
static void screen(const char* l1, const char* l2, const char* l3, const char* l4 = "") {
  lcd::clear();
  lcd::drawText(0, 0, l1);
  lcd::drawText(0, 8, l2);
  lcd::drawText(0, 16, l3);
  lcd::drawText(0, 24, l4);
  lcd::flush();
}

static bool bootPressed() { return digitalRead(BTN_BOOT) == LOW; }

// espera ate o teclado ficar sem nenhum par fechado por 'ms'
static void waitRelease(uint32_t ms = 60) {
  uint16_t t[2];
  uint32_t t0 = millis();
  while (millis() - t0 < ms) { if (scanPairs(t, 2) > 0) t0 = millis(); delay(2); }
}

void learn() {
  pinMode(BTN_BOOT, INPUT_PULLUP);
  Con.println();
  Con.println(F("================ MAPEAMENTO DAS TECLAS ================"));
  Con.println(F("Aperte cada tecla pedida no display. BOOT = pular tecla."));

  screen("MAPEAMENTO TECLAS", "Solte tudo...", "", "");
  while (bootPressed()) delay(10);
  delay(800);

  // 1) detecta vias em curto em repouso (mesma trilha / ligadas entre si)
  excluded = 0;
  uint16_t pr[32];
  int n = scanPairs(pr, 32, true);
  for (int i = 0; i < n && i < 32; i++) excluded |= 1UL << pb(pr[i]);
  if (n) {
    Con.printf("Atencao: %d par(es) em curto sem tecla apertada:\n", n);
    for (int i = 0; i < n && i < 32; i++)
      Con.printf("  V%02d <-> V%02d (V%02d sera ignorada)\n", pa(pr[i]) + 1, pb(pr[i]) + 1, pb(pr[i]) + 1);
  }

  // 2) uma tecla por vez
  for (int k = 0; k < K_COUNT; k++) {
    char l1[24], l2[24];
    snprintf(l1, sizeof l1, "Tecla %d/%d", k + 1, K_COUNT);
    snprintf(l2, sizeof l2, "> %s", KEY_NAMES[k]);
    screen(l1, "Aperte a tecla:", l2, "BOOT = pular");
    keyMap[k] = NOPAIR;

    uint16_t cand = NOPAIR; uint8_t cnt = 0;
    while (true) {
      if (bootPressed()) {                        // pular
        delay(30); while (bootPressed()) delay(10);
        Con.printf("%-14s -> (pulada)\n", KEY_NAMES[k]);
        break;
      }
      n = scanPairs(pr, 4);
      if (n == 1) {
        if (pr[0] == cand) cnt++; else { cand = pr[0]; cnt = 0; }
        if (cnt >= 8) {                            // ~estavel
          int dup = -1;
          for (int m = 0; m < k; m++) if (keyMap[m] == cand) dup = m;
          if (dup >= 0) {
            char l3[24]; snprintf(l3, sizeof l3, "= %s", KEY_NAMES[dup]);
            screen("Par ja usado por", l3, "Solte e tente", "outra vez");
            Con.printf("  (par V%02d+V%02d ja e de %s)\n", pa(cand) + 1, pb(cand) + 1, KEY_NAMES[dup]);
            waitRelease(); screen(l1, "Aperte a tecla:", l2, "BOOT = pular");
            cand = NOPAIR; cnt = 0; continue;
          }
          keyMap[k] = cand;
          Con.printf("%-14s -> V%02d (GPIO%2d)  +  V%02d (GPIO%2d)\n", KEY_NAMES[k],
                        pa(cand) + 1, KB_PINS[pa(cand)], pb(cand) + 1, KB_PINS[pb(cand)]);
          char l3[24]; snprintf(l3, sizeof l3, "V%02d + V%02d  OK", pa(cand) + 1, pb(cand) + 1);
          screen(l1, l2, l3, "Solte...");
          waitRelease();
          break;
        }
      } else if (n > 1) {
        screen(l1, "Mais de 1 par!", "Aperte so uma", "tecla");
        cand = NOPAIR; cnt = 0;
        waitRelease();
        screen(l1, "Aperte a tecla:", l2, "BOOT = pular");
      } else { cand = NOPAIR; cnt = 0; }
      delay(4);
    }
  }
  saveMap();
  screen("MAPA SALVO!", "Relatorio completo", "na Serial (115200)", "");
  printReport(Con);
  delay(1500);
}

// ------------------------------------------------------------------
//               RELATORIO: tabela + matriz + codigo C
// ------------------------------------------------------------------
void printReport(Stream& s) {
  s.println(F("\n================ MAPA COMPLETO DO TECLADO ================"));
  s.println(F("Vias numeradas olhando o verso (texto AL82MS legivel), da esquerda p/ direita."));
  s.println(F("Tecla           Via A (GPIO)    Via B (GPIO)"));
  uint32_t used = 0;
  for (int k = 0; k < K_COUNT; k++) {
    uint16_t c = keyMap[k];
    if (c == NOPAIR) { s.printf("%-15s (nao mapeada)\n", KEY_NAMES[k]); continue; }
    used |= (1UL << pa(c)) | (1UL << pb(c));
    s.printf("%-15s V%02d (GPIO%2d)    V%02d (GPIO%2d)\n", KEY_NAMES[k],
             pa(c) + 1, KB_PINS[pa(c)], pb(c) + 1, KB_PINS[pb(c)]);
  }

  // --- deduz linhas x colunas (grafo bipartido: vias = vertices, teclas = arestas)
  int8_t color[KB_LINES];
  for (int i = 0; i < KB_LINES; i++) color[i] = -1;
  bool bip = true;
  for (int st = 0; st < KB_LINES; st++) {
    if (!(used & (1UL << st)) || color[st] >= 0) continue;
    color[st] = 0;
    bool changed = true;
    while (changed) {
      changed = false;
      for (int k = 0; k < K_COUNT; k++) {
        uint16_t c = keyMap[k]; if (c == NOPAIR) continue;
        int a = pa(c), b = pb(c);
        if (color[a] >= 0 && color[b] < 0) { color[b] = 1 - color[a]; changed = true; }
        else if (color[b] >= 0 && color[a] < 0) { color[a] = 1 - color[b]; changed = true; }
        else if (color[a] >= 0 && color[a] == color[b]) bip = false;
      }
    }
  }
  int rows[KB_LINES], cols[KB_LINES], nr = 0, nc = 0;
  for (int i = 0; i < KB_LINES; i++) {
    if (color[i] == 0) rows[nr++] = i;
    else if (color[i] == 1) cols[nc++] = i;
  }
  if (nr > nc) { int t[KB_LINES]; memcpy(t, rows, sizeof t); memcpy(rows, cols, sizeof t);
                 memcpy(cols, t, sizeof t); int x = nr; nr = nc; nc = x; }

  s.printf("\nVias usadas: %d de %d. Nao usadas:", __builtin_popcount(used), KB_LINES);
  for (int i = 0; i < KB_LINES; i++) if (!(used & (1UL << i))) s.printf(" V%02d", i + 1);
  s.println();

  if (!bip) {
    s.println(F("\nAVISO: as conexoes nao formam uma matriz linha x coluna pura"));
    s.println(F("(alguma tecla liga duas vias do mesmo grupo). O firmware funciona"));
    s.println(F("mesmo assim, pois varre todos os pares de vias."));
  } else {
    s.printf("\n--- MATRIZ DEDUZIDA: %d linhas x %d colunas ---\n        ", nr, nc);
    for (int c = 0; c < nc; c++) s.printf("V%02d    ", cols[c] + 1);
    s.println();
    for (int r = 0; r < nr; r++) {
      s.printf("V%02d  | ", rows[r] + 1);
      for (int c = 0; c < nc; c++) {
        int a = rows[r] < cols[c] ? rows[r] : cols[c];
        int b = rows[r] < cols[c] ? cols[c] : rows[r];
        KeyId k = lookup(mk(a, b));
        char nm[8] = "  .   ";
        if (k != K_NONE) snprintf(nm, sizeof nm, "%-6.6s", KEY_NAMES[k]);
        s.printf("%s ", nm);
      }
      s.println();
    }
  }

  s.println(F("\n--- Codigo C (vias 1..19; 0 = nao mapeada) ---"));
  s.println(F("const uint8_t KEY_VIAS[50][2] = {"));
  for (int k = 0; k < K_COUNT; k++) {
    uint16_t c = keyMap[k];
    int a = c == NOPAIR ? 0 : pa(c) + 1, b = c == NOPAIR ? 0 : pb(c) + 1;
    s.printf("  {%2d,%2d}, // %s\n", a, b, KEY_NAMES[k]);
  }
  s.println(F("};"));
  s.println(F("==========================================================\n"));
}

void rawMonitor(Stream& s) {
  s.println(F("Monitor de pares (envie qualquer caractere para sair)"));
  uint16_t last[8]; int lastN = -1;
  delay(50);                                     // descarta o Enter que veio junto do 'R'
  while (s.available() && isspace(s.peek())) s.read();
  while (true) {
    if (s.available()) { int c = s.read(); if (c >= 0 && !isspace(c)) break; continue; }
    uint16_t pr[8];
    int n = scanPairs(pr, 8, true);
    if (n != lastN || (n > 0 && memcmp(pr, last, sizeof(uint16_t) * (n > 8 ? 8 : n)))) {
      if (n == 0) s.println(F("(nada)"));
      for (int i = 0; i < n && i < 8; i++)
        s.printf("V%02d(GPIO%d) + V%02d(GPIO%d)%s", pa(pr[i]) + 1, KB_PINS[pa(pr[i])],
                 pb(pr[i]) + 1, KB_PINS[pb(pr[i])], i == n - 1 ? "\n" : " | ");
      memcpy(last, pr, sizeof last); lastN = n;
    }
    delay(20);
  }
  delay(20);
  while (s.available()) s.read();
  s.println(F("Monitor encerrado."));
}

} // namespace kb
