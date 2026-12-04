// Chatbot de IA: Wi-Fi + HTTPS em uma tarefa FreeRTOS (a tela continua respondendo).
#pragma once
#include <string>
#include <vector>

namespace ai {
  enum State : uint8_t { IDLE, CONNECTING, SENDING, DONE, FAILED };

  struct Turn { std::string user, text, raw; };   // raw = "content" original (Claude) p/ reenviar

  // useHistory=false: pergunta avulsa (teste), nao entra na conversa
  bool  start(const std::string& userUtf8, bool useHistory = true);
  State state();                                  // DONE/FAILED ficam ate o proximo start()
  uint32_t seq();                                 // +1 a cada pedido terminado (ok, erro ou cancelado)
  uint32_t elapsedMs();
  const std::string& error();                     // mensagem (UTF-8) quando FAILED
  const std::string& lastAnswer();                // texto da ultima resposta (UTF-8)
  const std::string& pending();                   // pergunta em andamento / ultima enviada
  void  cancel();                                 // descarta a resposta em andamento
  bool  busy();
  void  shutdown();                               // cancela e desliga o Wi-Fi (agora ou ao terminar)

  const std::vector<Turn>& history();
  void  clearHistory();

  bool  wifiConnected();
  bool  wifiConnectBlocking(uint32_t timeoutMs);
  void  wifiOff();
  const char* configProblem();                    // nullptr se Wi-Fi e chave estao configurados
}
