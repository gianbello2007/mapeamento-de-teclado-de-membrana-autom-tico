// Configuracoes do modo oculto: Wi-Fi, provedor/chave de IA, codigo secreto.
// Gravadas na NVS (flash). Ajustadas por comandos na serial (ou pela pagina do Web Flasher).
#pragma once
#include <Arduino.h>

enum AiProvider : uint8_t { PROV_CLAUDE = 0, PROV_COMPAT = 1 };

struct AppConfig {
  String ssid, pass;
  uint8_t provider = PROV_CLAUDE;
  String baseUrl;       // so para PROV_COMPAT (ex.: https://api.groq.com/openai/v1)
  String model;
  String key;
  String effort;        // so Claude: low | medium | high
  String code;          // codigo secreto (digitos e '.')
  bool insecureTls = false;
};

namespace cfg {
  extern AppConfig c;
  void load();
  void save();
  // trata uma linha de comando da serial; retorna true se reconheceu
  bool handleCommand(const String& line, Stream& out);
  void printStatus(Stream& out);
  String maskedKey();
  const char* providerName();
  void printHelp(Stream& out);
}
