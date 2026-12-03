// Varredura "qualquer-com-qualquer" das 19 vias da membrana + mapeamento guiado
#pragma once
#include <Arduino.h>
#include "keys.h"

namespace kb {
  const uint16_t NOPAIR = 0xFFFF;
  void     begin();                 // configura pinos e carrega o mapa da NVS
  bool     hasMap();                // existe mapa salvo?
  int      scanPairs(uint16_t* out, int maxOut, bool raw = false);
  KeyId    poll();                  // chamar a cada ~5 ms; retorna tecla pressionada (com debounce/auto-repeat)
  bool     anyPressed();
  void     learn();                 // mapeamento guiado (bloqueante)
  void     printReport(Stream& s);  // imprime mapa completo + matriz + codigo C
  void     rawMonitor(Stream& s);   // mostra pares em tempo real (ate chegar algo na serial)
  bool     keyPins(KeyId k, int& gpioA, int& gpioB);
  uint16_t pairOf(KeyId k);
}
