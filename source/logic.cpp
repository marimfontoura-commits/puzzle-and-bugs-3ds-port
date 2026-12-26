#include "logic.h"
#include <algorithm>
#include <cmath>

namespace {
constexpr int NEVER = 1 << 20;
uint32_t state = 1;

int pick(int n) { return (int)std::floor(Logic::random() * n); }

template <class T> void shuffle(std::vector<T>& a) {
  for (int i = (int)a.size() - 1; i > 0; i--) std::swap(a[i], a[pick(i + 1)]);
}

// O tabuleiro em bits, uma casa por bit: as contas do gerador se repetem milhares de vezes.
struct Bits {
  uint32_t full, top, bottom, left, right;
  int cols;
  explicit Bits(const Level& l) : cols(l.cols) {
    full = l.size() == 32 ? ~0u : (1u << l.size()) - 1;
    top = (1u << cols) - 1; bottom = top << (l.rows - 1) * cols; left = right = 0;
    for (int y = 0; y < l.rows; y++) { left |= 1u << y * cols; right |= 1u << (y * cols + cols - 1); }
  }
  uint32_t near4(uint32_t m) const { return ((m << cols) | (m >> cols) | ((m & ~right) << 1) | ((m & ~left) >> 1)) & full; }
  uint32_t near8(uint32_t m) const { uint32_t r = m | ((m & ~right) << 1) | ((m & ~left) >> 1); return (r | (r << cols) | (r >> cols)) & full; }
  // Dá para ir da linha de baixo à de cima só por estas casas?
  bool crosses(uint32_t ok) const {
    uint32_t seen = ok & bottom;
    for (uint32_t more = seen; more;) { if (seen & top) return true; more = near4(seen) & ok & ~seen; seen |= more; }
    return false;
  }
  // Quantas casas tem a travessia mais curta.
  int shortest(uint32_t ok) const {
    uint32_t seen = ok & bottom, more = seen;
    for (int n = 1; more; n++) { if (more & top) return n; more = near4(more) & ok & ~seen; seen |= more; }
    return NEVER;
  }
};

struct Masks {
  uint32_t color[COLORS] = {}, shape[SHAPES] = {}, open = 0;
  Masks(const Level& l, const Tile* t) {
    for (int i = 0; i < l.size(); i++) {
      if (t[i].o == LEAF) { color[t[i].c] |= 1u << i; shape[t[i].s] |= 1u << i; }
      if (t[i].o == LEAF || t[i].o == HOLE) open |= 1u << i;
    }
  }
  bool cross(const Level& l, const Bits& b, Bug g) const {
    return (l.only != BY_SHAPE && b.crosses(color[g.c])) || (l.only != BY_COLOR && b.crosses(shape[g.s]));
  }
  // Há folhas suficientes, da cor ou da forma, para montar uma rota?
  bool feasible(const Level& l, Bug g, int need) const {
    int c = __builtin_popcount(color[g.c]), s = __builtin_popcount(shape[g.s]);
    return l.only == BY_COLOR ? c >= need : l.only == BY_SHAPE ? s >= need : c >= need || s >= need;
  }
};

bool matches(const Tile& t, Bug b, Rule key) { return t.o == LEAF && (key == BY_COLOR ? t.c == b.c : t.s == b.s); }

Route routeBy(const Level& l, const Tile* t, int start, Bug bug, Rule key) {
  Route r;
  if (start < 0 || !matches(t[start], bug, key)) return r;
  int prev[MAX_CELLS], best = start;
  std::fill(prev, prev + MAX_CELLS, -2); prev[start] = -1;
  std::vector<int> queue{start};
  for (size_t q = 0; q < queue.size(); q++) {
    int i = queue[q];
    if (l.row(i) < l.row(best)) best = i;
    if (!l.row(i)) break;
    for (int n : Logic::neighbors(l, i)) if (prev[n] == -2 && matches(t[n], bug, key)) { prev[n] = i; queue.push_back(n); }
  }
  for (int i = best; i != -1; i = prev[i]) r.path.push_back(i);
  std::reverse(r.path.begin(), r.path.end());
  r.ok = true; r.key = key; r.reach = l.row(best); r.win = !r.reach;
  return r;
}

// Toda folha alcança qualquer casa livre, sem corredor de uma casa só no meio do caminho.
bool roomy(const Level& l, const Tile* t) {
  Bits b(l); uint32_t open = Masks(l, t).open;
  for (int i = 0; i < l.size(); i++) {
    if (open >> i & 1) {
      uint32_t rest = open & ~(1u << i), seen = rest & -rest;
      for (uint32_t more = seen; more;) { more = b.near8(seen) & rest & ~seen; seen |= more; }
      if (seen != rest) return false;
    } else if (t[i].o == DEW && __builtin_popcount(b.near8(1u << i) & open) < 2) return false;
  }
  return true;
}
}  // namespace

namespace Logic {
void seed(uint32_t s) { state = s; }
double random() {
  state += 0x6D2B79F5u;
  uint32_t t = (state ^ state >> 15) * (1 | state);
  t = (t + (t ^ t >> 7) * (61 | t)) ^ t;
  return (t ^ t >> 14) / 4294967296.0;
}

std::vector<int> neighbors(const Level& l, int i) {
  std::vector<int> out; int x = l.col(i), y = l.row(i);
  if (y > 0) out.push_back(i - l.cols);
  if (x > 0) out.push_back(i - 1);
  if (x < l.cols - 1) out.push_back(i + 1);
  if (y < l.rows - 1) out.push_back(i + l.cols);
  return out;
}
std::vector<int> around(const Level& l, int i) {
  std::vector<int> out; int x = l.col(i), y = l.row(i);
  for (int b = y - 1; b <= y + 1; b++) for (int a = x - 1; a <= x + 1; a++)
    if ((a != x || b != y) && a >= 0 && b >= 0 && a < l.cols && b < l.rows) out.push_back(b * l.cols + a);
  return out;
}

// A folha inicial declara a regra. Se combina em cor e forma, vale a que chega mais perto da saída.
Route route(const Level& l, const Tile* t, int start, Bug bug) {
  Route c, s;
  if (l.only != BY_SHAPE) c = routeBy(l, t, start, bug, BY_COLOR);
  if (l.only != BY_COLOR) s = routeBy(l, t, start, bug, BY_SHAPE);
  if (!c.ok || !s.ok) return c.ok ? c : s;
  if (c.reach != s.reach) return c.reach < s.reach ? c : s;
  return s.path.size() < c.path.size() ? s : c;
}

// A joaninha parou, mas iria mais longe se pudesse trocar de regra no meio?
bool mixed(const Level& l, const Tile* t, const Route& r, Bug bug) {
  if (r.win) return false;
  Bits b(l); Masks m(l, t);
  uint32_t ok = m.color[bug.c] | m.shape[bug.s], seen = 0;
  for (int i : r.path) seen |= 1u << i;
  for (uint32_t more = seen; more;) { more = b.near4(seen) & ok & ~seen; seen |= more; }
  return seen & ((1u << r.reach * l.cols) - 1);
}

bool canCross(const Level& l, const Tile* t, Bug bug) { return Masks(l, t).cross(l, Bits(l), bug); }

std::vector<int> dewNear(const Level& l, const Tile* t, int i) {
  std::vector<int> out;
  for (int n : neighbors(l, i)) if (t[n].o == DEW) out.push_back(n);
  return out;
}

std::vector<int> slide(const Level& l, const Tile* t, int from, int to, int max) {
  if (!t[to].free()) return {};
  auto far = [&](int a) { int x = l.col(a) - l.col(to), y = l.row(a) - l.row(to); return x * x + y * y; };
  std::vector<std::vector<int>> front{{from}};
  for (int n = 0; n < max; n++) {
    std::vector<std::vector<int>> next;
    for (auto& p : front) {
      auto list = around(l, p.back());
      std::stable_sort(list.begin(), list.end(), [&](int a, int b) { return far(a) < far(b); });
      for (int c : list) {
        if (!t[c].free() || std::find(p.begin(), p.end(), c) != p.end()) continue;
        auto way = p; way.push_back(c);
        if (c == to) { way.erase(way.begin()); return way; }
        next.push_back(way);
      }
    }
    front = next;
  }
  return {};
}

std::vector<int> nudge(const Level& l, const Tile* tiles, Bug bug, int max) {
  std::vector<std::vector<int>> front;
  for (int i = 0; i < l.size(); i++) if (tiles[i].free()) front.push_back({i});
  for (int n = 0; n < max; n++) {
    std::vector<std::vector<int>> next;
    for (auto& w : front) for (int c : around(l, w.back())) {
      if (!tiles[c].free() || std::find(w.begin(), w.end(), c) != w.end()) continue;
      auto cells = w; cells.push_back(c);
      Tile t[MAX_CELLS]; std::copy(tiles, tiles + l.size(), t);
      for (size_t k = 1; k < cells.size(); k++) std::swap(t[cells[k - 1]], t[cells[k]]);
      if (canCross(l, t, bug)) return cells;
      next.push_back(cells);
    }
    front = next;
  }
  return {};
}

int stars(int moves, int bugs) { return moves < bugs ? 4 : std::max(1, 3 - (moves - bugs)); }

// Preenche os vazios. As joaninhas à vista continuam com solução sempre que possível, e nenhuma ganha
// rota de graça. "bugs" vem na ordem da bandeja; as primeiras "seen" estão à vista.
void refill(const Level& l, Tile* tiles, const std::vector<Bug>& bugs, int seen) {
  const int size = l.size(), nb = bugs.size(), shown = std::min(seen, nb);
  if (std::none_of(tiles, tiles + size, [](const Tile& t) { return t.o == HOLE; })) return;
  Bits bits(l); Masks before(l, tiles);
  const int need = bits.shortest(before.open), goal = shown * 20 + std::max(0, nb - seen) * 2 + 9;
  std::vector<bool> ready;
  for (Bug b : bugs) ready.push_back(before.cross(l, bits, b));
  Tile best[MAX_CELLS]; int top = -1;
  for (int n = 0; n < 500; n++) {
    double bias = nb ? n / 550.0 : 0;
    Tile t[MAX_CELLS];
    for (int i = 0; i < size; i++) {
      t[i] = tiles[i];
      if (t[i].o != HOLE) continue;
      t[i].o = LEAF; t[i].c = l.colors[pick(l.ncolors)]; t[i].s = pick(SHAPES);
      if (random() < bias) { Bug b = bugs[pick(shown)]; if (random() < .5) t[i].c = b.c; else t[i].s = b.s; }
    }
    Masks m(l, t); int score = 0;
    for (int i = 0; i < nb; i++) if (m.feasible(l, bugs[i], need)) score += i < seen ? 20 : 2;
    if (score > 0) {
      bool clean = true;
      for (int i = 0; clean && i < nb; i++) clean = ready[i] || !m.cross(l, bits, bugs[i]);
      if (clean) score += 9;
    }
    if (score > top) { top = score; std::copy(t, t + size, best); }
    if (score == goal) break;
  }
  if (nb && top < 20) {
    Masks m(l, best); bool any = false;
    for (Bug b : bugs) any = any || m.feasible(l, b, need);
    if (!any) {  // raro: garante a solução com folhas que servem a duas joaninhas
      Bug a = bugs[0], b = nb > 1 ? bugs[1] : a;
      for (int i = 0; i < size; i++) if (tiles[i].o == HOLE) tiles[i] = {a.c, l.only ? a.s : b.s, LEAF};
      return;
    }
  }
  std::copy(best, best + size, tiles);
}
}  // namespace Logic

// ---------- níveis criados pelo jogo ----------
namespace {
struct Wish { double hard = -1; int bugs = 0, ncolors = 0; const int8_t* colors = nullptr; Rule only = ANY; int theme = LEAF; };

double effort(int n) {
  double r = Logic::random();
  return std::max(.05, std::min(1., .3 + .5 * std::min(1., n / 80.) + r * .2 - (n % 5 == 0 ? .3 : 0)));
}
int rounded(double v) { return (int)std::floor(v + .5); }

void terrain(Level& l, double hard, int only) {
  constexpr int BOTH = -1, drawn[] = {BLOCK, DEW, BOTH, BOTH};
  const int size = l.size(), cols = l.cols;
  int theme = drawn[pick(4)]; bool turn = pick(2) == 0;
  if (only) theme = only;
  for (int i = 0; i < size; i++) l.tiles[i] = {0, 0, HOLE};
  int left = rounded(2 + hard * 8), blocks = 6;
  std::vector<int> order; for (int i = 0; i < size; i++) order.push_back(i);
  shuffle(order);
  for (int i : order) {
    if (left <= 0) break;
    if (l.tiles[i].o != HOLE) continue;
    int twin = turn ? size - 1 - i : i / cols * cols + cols - 1 - i % cols, count = twin == i ? 1 : 2;
    int o = theme == BOTH ? (pick(2) ? DEW : BLOCK) : theme;
    if (o == BLOCK && (blocks -= count) < 0) continue;
    l.tiles[i].o = l.tiles[twin].o = o; left -= count;
  }
}

bool attempt(Level& l, int n, const Wish& w) {
  double hard = w.hard >= 0 ? w.hard : effort(n);
  l = Level(); l.only = w.only;
  l.ncolors = w.ncolors ? w.ncolors : 4 + std::min(2, (int)std::floor(hard * 3));
  if (w.colors) std::copy(w.colors, w.colors + l.ncolors, l.colors);
  else {
    std::vector<int> c{GREEN, RED, PURPLE, YELLOW, CYAN, BLUE}; shuffle(c);
    std::copy(c.begin(), c.begin() + l.ncolors, l.colors);
  }
  terrain(l, hard, w.theme);
  auto open = [&](int y) { int k = 0; for (int x = 0; x < l.cols; x++) k += l.tiles[y * l.cols + x].o == HOLE; return k; };
  int need = Bits(l).shortest(Masks(l, l.tiles).open);
  if (need > 8 || open(0) < 2 || open(l.rows - 1) < 3 || !roomy(l, l.tiles)) return false;

  std::vector<Bug> all;
  for (int c = 0; c < l.ncolors; c++) for (int s = 0; s < SHAPES; s++) all.push_back({l.colors[c], (int8_t)s});
  shuffle(all);
  l.nbugs = w.bugs ? w.bugs : 3 + rounded(hard * 6);
  all.resize(l.nbugs); std::copy(all.begin(), all.end(), l.bugs);
  auto trait = [&](int i) { return l.only == BY_SHAPE ? all[i].s : all[i].c; };
  if (trait(0) == trait(1) || trait(0) == trait(2) || trait(1) == trait(2)) return false;
  Logic::refill(l, l.tiles, all);
  Masks m(l, l.tiles); Bits b(l);
  for (int i = 0; i < 3; i++) if (!m.feasible(l, all[i], need)) return false;
  for (Bug g : all) if (m.cross(l, b, g)) return false;
  return true;
}

Level build(int seed, const Wish& w, int n) {
  uint32_t kept = state; Level l;
  for (int k = 0;; k++) { Logic::seed(seed + k * 104729); if (attempt(l, n, w)) break; }
  state = kept;
  return l;
}
}  // namespace

Level Endless::make(int n) { Level l = build(n * 7919, {}, n); l.n = n; return l; }

namespace {
constexpr int8_t COOL[] = {CYAN, BLUE, PURPLE, GREEN};
// Na ordem de KINDS, em daily.js: passos, coração, cor, forma, fila, orvalho, tons frios.
struct DailyKind { Wish wish; int hearts, limit; };
const DailyKind DAILY[Daily::KINDS] = {
  {{.45, 5}, 3, 1}, {{.45, 5}, 1, 0}, {{.45, 5, 4, nullptr, BY_COLOR}, 3, 0}, {{.45, 5, 5, nullptr, BY_SHAPE}, 3, 0},
  {{.45, 9}, 3, 0}, {{.8, 5, 0, nullptr, ANY, DEW}, 3, 0}, {{.45, 6, 4, COOL}, 3, 0},
};
std::vector<int> bag(int week) {
  uint32_t kept = state; std::vector<int> k{0, 1, 2, 3, 4, 5, 6};
  Logic::seed(week * 6151 + 17); shuffle(k); state = kept;
  return k;
}
}  // namespace

int Daily::kindOf(int day) {
  int start = monday(day); auto now = bag(start);
  if (now[0] == bag(start - 7).back()) std::swap(now[0], now[1]);
  return now[day - start];
}
Level Daily::at(int day) {
  const DailyKind& k = DAILY[kindOf(day)];
  Level l = build(day * 6007 + 5, k.wish, 0);
  l.hearts = k.hearts; l.limit = k.limit ? l.nbugs + k.limit : 0;
  return l;
}
