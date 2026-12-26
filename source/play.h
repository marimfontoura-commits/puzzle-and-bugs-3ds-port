// A partida: tabuleiro na tela de baixo, jardim e placas na de cima. Inclui o tutorial.
#pragma once
#include <string>
#include "board.h"
#include "save.h"

struct Input {
  u32 down = 0, held = 0, repeat = 0;                       // botões
  bool touching = false, pressed = false, released = false;  // caneta
  Vec pen, from;                                            // onde está (ou estava, ao soltar) e onde encostou
  bool dragged = false;                                     // já se afastou de onde encostou
};
extern Input in;

namespace Play {
  void start(int lv, bool news);
  void startDaily();
  void load(bool daily);               // continua uma partida guardada
  void startTutorial(bool back);       // back: volta para a partida que estava aberta
  void endTutorial();
  void again();
  bool teaching();
  bool ready();                        // há uma partida aberta
  Match& match();
  const Level& level();
  const char* title();
  std::string number();                // "Nível 3" ou "Desafio"
  void resume();                       // ao fechar um menu: mostra o resultado, se a partida já acabou
  void update(bool active);            // active: sem nenhum menu por cima
  void drawBottom();
  void drawTop(bool plates);
}
const char* titleOf(int lv);
News newsOf(int lv);
