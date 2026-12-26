// Menus e telas que não são a partida.
#pragma once
#include <functional>
#include <string>

namespace Ui {
  enum Screen { HOME, MENU, MAP, PLAY, PAUSE, WIN, LOSE, NEWS, GRADUATE, DAILY, HELP, SETTINGS, CREDITS };
  void open(Screen);        // troca de tela
  void push(Screen);        // abre por cima, guardando para onde voltar
  void back();
  Screen screen();
  void later(std::function<void()>);  // faz no fim do quadro
  void update();
  void drawBottom();
  void drawTop();
  void drawStars(int stars, float cx, float cy, bool big = false, double from = -1);
}
