// As regras do jogo, sem nada de tela. É a tradução de logic.js, endless.js e daily.js da versão web:
// o mesmo sorteio, na mesma ordem, para que cada nível e cada desafio do dia sejam iguais nas duas.
// tests/compare.sh confere isso.
#pragma once
#include <cstdint>
#include <vector>

enum Color : int8_t { GREEN, RED, PURPLE, YELLOW, CYAN, BLUE, COLORS };
enum Shape : int8_t { MAPLE, MOON, ROUND, CLOVER, SHAPES };
enum Kind : int8_t { LEAF, BLOCK, DEW, HOLE };  // HOLE: vazio, à espera de uma folha nova
enum Rule : int8_t { ANY, BY_COLOR, BY_SHAPE };

constexpr int MAX_CELLS = 30, MAX_BUGS = 9, SLOTS = 3;

struct Tile {
  int8_t c = 0, s = 0, o = LEAF;
  bool free() const { return o == LEAF; }
  bool operator==(const Tile& t) const { return c == t.c && s == t.s && o == t.o; }
};
struct Bug { int8_t c = 0, s = 0; };
struct Text3 { const char* in[3]; };  // português, inglês, espanhol

struct Level {
  int n = 0, cols = 5, rows = 6, hearts = 3, limit = 0;
  Rule only = ANY;
  int nbugs = 0, ncolors = 0;
  Bug bugs[MAX_BUGS];
  int8_t colors[COLORS] = {};
  Tile tiles[MAX_CELLS];
  int size() const { return cols * rows; }
  int row(int i) const { return i / cols; }
  int col(int i) const { return i % cols; }
  bool entry(int i) const { return i >= (rows - 1) * cols && i < size(); }
};

struct Route {
  bool ok = false, win = false;
  Rule key = ANY;
  int reach = 0;
  std::vector<int> path;
};

namespace Logic {
  std::vector<int> neighbors(const Level&, int i);
  std::vector<int> around(const Level&, int i);  // com as diagonais, para arrastar folhas
  Route route(const Level&, const Tile*, int start, Bug);
  bool mixed(const Level&, const Tile*, const Route&, Bug);
  bool canCross(const Level&, const Tile*, Bug);
  std::vector<int> dewNear(const Level&, const Tile*, int i);
  std::vector<int> slide(const Level&, const Tile*, int from, int to, int max = 2);
  std::vector<int> nudge(const Level&, const Tile*, Bug, int max = 4);  // a folha e as casas por onde ela passa
  int stars(int moves, int bugs);
  void refill(const Level&, Tile*, const std::vector<Bug>& bugs, int seen = SLOTS);
  void seed(uint32_t);
  double random();
}

namespace Endless { Level make(int n); }

namespace Daily {
  constexpr int KINDS = 7;
  int kindOf(int day);
  Level at(int day);
  inline int monday(int day) { return day - (day + 3) % 7; }
}
