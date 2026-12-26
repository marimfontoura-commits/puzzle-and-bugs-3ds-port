// O progresso, guardado no cartão SD em /3ds/puzzle-and-bugs/save.dat.
#pragma once
#include "logic.h"

constexpr int MAX_LEVEL = 999, DAYS = 400, GARDEN = 24;

// Uma partida. lv: índice do nível (o primeiro é 0); day: o desafio do dia, ou 0.
struct Match {
  int32_t lv = -1, day = 0, moves = 0;
  int8_t hearts = 3, nbugs = 0, nqueue = 0, record = 0;
  Tile tiles[MAX_CELLS];
  Bug bugs[MAX_BUGS];
  int8_t done[MAX_BUGS] = {}, slots[SLOTS] = {-1, -1, -1}, queue[MAX_BUGS] = {};
  bool exists() const { return nbugs > 0; }
  bool over() const { for (int i = 0; i < nbugs; i++) if (!done[i]) return false; return true; }
};
struct Mark { uint16_t moves = 0; uint8_t stars = 0; };  // stars: 0 não venceu, 1 a 3, 4 são três ciano
struct DayMark { int32_t day = 0; Mark mark; };

struct Save {
  char magic[4] = {'P', 'B', '3', 'D'};
  int32_t version = 1;
  int8_t lang = -1, music = 1, effects = 1, wiggle = 1, taught = 0, onDaily = 0;
  int32_t last = 0, drawn = 0;  // último nível jogado; último dia em que o sorteio apareceu
  Mark best[MAX_LEVEL + 1];
  DayMark days[DAYS];            // os desafios vencidos, em roda: o dia d fica na posição d % DAYS
  Match game, daily;
  int32_t freed = 0;             // joaninhas libertadas até hoje
  Bug garden[GARDEN];            // as últimas a chegar, em roda

  Mark dayMark(int d) const { const DayMark& m = days[d % DAYS]; return m.day == d ? m.mark : Mark(); }
  int streak(int today) const { int n = 0, d = dayMark(today).stars ? today : today - 1; while (n < DAYS && dayMark(d).stars) n++, d--; return n; }
  int open() const { int top = 0; for (int i = 0; i <= MAX_LEVEL; i++) if (best[i].stars) top = i + 2; return top < 12 ? 12 : top > MAX_LEVEL + 1 ? MAX_LEVEL + 1 : top; }
};

extern Save save;
void loadSave();
void keep();            // marca que mudou; grava daqui a pouco, quando a caneta estiver longe da tela
void flushSave(bool force, bool idle = true);
int today();            // o dia de hoje, pelo relógio do aparelho
