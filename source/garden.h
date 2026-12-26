// O jardim da tela de cima, onde ficam as joaninhas libertadas. Ele ganha plantas e enfeites aos poucos.
#pragma once
#include "gfx.h"
#include "logic.h"

namespace Garden {
  void init();                    // põe no jardim as joaninhas guardadas
  // Uma joaninha saiu pelo topo da tela de baixo, na altura x: ela entra por aqui. Devolve o enfeite novo, ou -1.
  int welcome(Bug, float x);
  int nextGift();                 // quantas faltam para o próximo enfeite; 0 se já tem todos
  void party();                   // todas pulam
  void update();
  void draw();
}
