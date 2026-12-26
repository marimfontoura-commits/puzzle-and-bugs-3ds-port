// O tabuleiro na tela: folhas e joaninhas que se mexem. Serve à partida, ao tutorial e às demonstrações.
#pragma once
#include <algorithm>
#include <cmath>
#include "co.h"
#include "gfx.h"

// Uma posição que desliza de um ponto a outro.
struct Mover {
  Vec from, to; double start = 0; float ms = 0; bool even = false;
  void jump(Vec p) { from = to = p; ms = 0; }
  void go(Vec p, float time, bool steady = false) { from = at(); to = p; start = now; ms = time; even = steady; }
  Vec at() const {
    float t = ms <= 0 ? 1 : std::clamp<float>((now - start) / ms, 0, 1); if (!even) t = 1 - (1 - t) * (1 - t);
    return {from.x + (to.x - from.x) * t, from.y + (to.y - from.y) * t};
  }
};
// Quanto já passou de um efeito que começou em "from" e dura "ms": de 0 a 1, ou -1 se não está acontecendo.
inline float during(double from, float ms) { return from < 0 || now < from || now >= from + ms ? -1 : (now - from) / ms; }
inline float shaking(double from) { float t = during(from, 400); return t < 0 ? 0 : std::sin(t * 12.57f) * -5 * (1 - t * .5f); }

struct Leaf {
  Tile t; Mover pos;
  double born = -1, gone = -1, melt = -1, shake = -1, squash = -1, turn = -1, sway = -1;
  bool held = false, lifted = false, dim = false; float tilt = 0, side = 1, shade = 0;
};
enum class LeafSize { GAME, DEMO, TUTORIAL };

struct Beetle {
  Bug bug; Mover pos;
  bool here = false, walking = false, held = false, selected = false;
  float face = 0, faceTo = 0, fade = 1, fadeTo = 1, idle = 0;
  double yay = -1, no = -1, hop = -1;
  void turn(float a) { faceTo = a; }
};
enum class BugSize { GAME, TUTORIAL };

struct Board {
  const Level* level = nullptr;
  LeafSize size = LeafSize::GAME;
  float x = 0, y = 0, pitch = 38;       // canto de cima e lado de uma casa
  Leaf leaf[MAX_CELLS];
  double walked[MAX_CELLS];
  Board() { std::fill(walked, walked + MAX_CELLS, -1); }

  Vec center(int i) const { return {x + (level->col(i) + .5f) * pitch, y + (level->row(i) + .5f) * pitch}; }
  int cellAt(Vec p, float slack = 0) const;
  void place(int i, const Tile& t, double born = -1);
  void draw(float dx = 0, int skip = -1);       // as folhas; skip: a que é desenhada por cima, na mão
  void drawLeaf(int i, float dx = 0, bool big = false);
  void trace(const std::vector<int>& path, float alpha = 1);
};
void drawBeetle(const Beetle&, BugSize = BugSize::GAME, float dx = 0);
void updateBeetle(Beetle&);
// Para onde a joaninha olha ao ir de uma casa a outra, em graus. Dá meia-volta pelo lado mais curto.
float heading(const Level&, int from, int to, float before);
