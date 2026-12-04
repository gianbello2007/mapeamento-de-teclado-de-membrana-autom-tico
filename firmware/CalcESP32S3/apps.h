// Modo oculto: abre com o codigo secreto (padrao "1.2.3" e "=").
// Menu com Chat IA, Calculo, Equacoes, Geometria analitica e Configuracoes.
#pragma once
#include "keys.h"
#include "calc.h"

namespace apps {
  enum Action { A_NONE, A_EXIT, A_POWEROFF };
  void   open(CalcState* st);
  bool   active();
  Action onKey(KeyId k);
  void   tick();             // chamar a cada volta do loop()
  bool   needsRender();
  void   render();
  bool   busy();             // IA trabalhando (nao desligar sozinho)
}
