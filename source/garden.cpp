#include "garden.h"
#include <algorithm>
#include <cmath>
#include <vector>
#include "co.h"
#include "save.h"

namespace Garden {
namespace {
// Os enfeites, na ordem em que aparecem. need: quantas joaninhas libertadas. O nome está em T_decor_*.
struct Item { int art; float x, y; };  // y: a base do desenho
struct Gift { int need; TextId name; std::vector<Item> items; };
const std::vector<Gift> GIFTS = {
  {3, T_decor_stones, {{A_STONE_A, 138, 236}, {A_STONE_B, 152, 215}, {A_STONE_A, 140, 197}, {A_STONE_B, 121, 180}, {A_STONE_A, 111, 160}, {A_STONE_B, 124, 141}}},
  {8, T_decor_daisies, {{A_DAISIES, 232, 112}, {A_DAISIES, 42, 178}}},
  {15, T_decor_mushrooms, {{A_MUSHROOMS, 196, 196}}},
  {24, T_decor_tulips, {{A_TULIPS, 356, 128}, {A_TULIPS, 86, 226}}},
  {36, T_decor_pond, {{A_POND, 298, 188}}},
  {50, T_decor_bush, {{A_BUSH, 28, 232}, {A_BUSH, 376, 232}}},
  {66, T_decor_can, {{A_CAN, 178, 122}}},
  {84, T_decor_butterflies, {}},
  {104, T_decor_sunflowers, {{A_SUNFLOWERS, 368, 184}}},
  {128, T_decor_house, {{A_HOUSE, 66, 126}}},
};
constexpr int BUTTERFLIES = 7, CROWD = 16;  // CROWD: quantas passeiam ao mesmo tempo
double popped[16];  // quando cada enfeite apareceu, para ele brotar na tela

struct Walker { Bug bug; Vec p; float a, to; bool walking; double until, hop; bool entering; };
std::vector<Walker> walkers;
bool has(int g) { return save.freed >= GIFTS[g].need; }

// Longe do lago, dos enfeites mais largos e das placas do alto.
bool clear(Vec p) {
  if (p.x < 14 || p.x > 386 || p.y < 66 || p.y > 226) return false;
  for (size_t g = 1; g < GIFTS.size(); g++) if (has(g)) for (auto& i : GIFTS[g].items) {
    bool pond = i.art == A_POND; float dx = (p.x - i.x) / (pond ? 74 : 26), dy = (p.y - i.y + (pond ? 30 : 8)) / (pond ? 42 : 18);
    if (dx * dx + dy * dy < 1) return false;
  }
  return true;
}
Vec spot() { for (int k = 0; k < 40; k++) { Vec p{rnd(20, 380), rnd(72, 220)}; if (clear(p)) return p; } return {200, 150}; }
void add(Bug b, Vec p, bool entering) {
  if (walkers.size() >= CROWD) walkers.erase(walkers.begin());  // a mais antiga vai passear
  walkers.push_back({b, p, entering ? 0 : rnd(-3, 3), 0, entering, now + (entering ? 1300 : rnd(0, 3000)), -1, entering});
  if (!entering) walkers.back().to = walkers.back().a;
}
}  // namespace

void init() {
  std::fill(popped, popped + 16, -1e6);
  for (int k = std::max<int>(0, save.freed - CROWD); k < save.freed; k++) add(save.garden[k % GARDEN], spot(), false);
}
int welcome(Bug b, float x) {
  add(b, {x + (TOP_W - BOT_W) / 2, H + 18}, true);
  save.garden[save.freed % GARDEN] = b; save.freed++;
  for (size_t g = 0; g < GIFTS.size(); g++) if (save.freed == GIFTS[g].need) { popped[g] = now + 900; return GIFTS[g].name; }
  return -1;
}
int nextGift() { for (auto& g : GIFTS) if (save.freed < g.need) return g.need - save.freed; return 0; }
void party() { for (auto& w : walkers) w.hop = now + rnd(0, 500); }

void update() {
  for (size_t k = 0; k < walkers.size(); k++) {
    Walker& w = walkers[k];
    if (w.entering && now > w.until) w.entering = false;
    if (now > w.until) {
      w.walking = !w.walking && now > w.hop + 1700; w.until = now + (w.walking ? rnd(700, 2600) : rnd(900, 4200));
      if (w.walking) { Vec g = spot(); w.to = std::atan2(g.x - w.p.x, w.p.y - g.y); }
    }
    for (auto& o : walkers) if (&o != &w && !w.entering && !o.entering) {  // quem se encostou se afasta devagar
      float x = w.p.x - o.p.x, y = w.p.y - o.p.y, far = std::hypot(x, y);
      if (far < 24 && far > .1f) { Vec q{w.p.x + x / far * .3f, w.p.y + y / far * .3f}; if (clear(q)) w.p = q; }
    }
    float d = std::remainder(w.to - w.a, 6.2832f); w.a += std::clamp(d, -.09f, .09f);
    if (!w.walking || (now >= w.hop && now < w.hop + 1700 && w.hop > 0)) continue;
    float v = w.entering ? 1.1f : .42f; Vec q{w.p.x + std::sin(w.a) * v, w.p.y - std::cos(w.a) * v};
    bool crowd = false;
    for (auto& o : walkers) if (&o != &w && std::hypot(o.p.x - q.x, o.p.y - q.y) < 20 && std::hypot(o.p.x - w.p.x, o.p.y - w.p.y) > std::hypot(o.p.x - q.x, o.p.y - q.y)) crowd = true;
    if (!w.entering && (crowd || (!clear(q) && clear(w.p)))) { w.walking = false; w.until = now + rnd(300, 900); }
    else w.p = q;
  }
}

void draw() {
  Gfx::lawn(0, -3);
  if (has(0)) for (auto& i : GIFTS[0].items) Gfx::draw(i.art, i.x, i.y - 8, {.scale = (float)std::clamp((now - popped[0]) / 300, 0., 1.), .depth = -3});
  if (has(4)) for (auto& i : GIFTS[4].items) Gfx::draw(i.art, i.x, i.y - 30, {.scale = (float)std::clamp((now - popped[4]) / 300, 0., 1.), .depth = -3});
  // O que está mais embaixo na tela fica na frente.
  struct Thing { float base; int kind, k, j; }; std::vector<Thing> all;
  for (size_t g = 1; g < GIFTS.size(); g++) if (g != 4 && has(g)) for (size_t j = 0; j < GIFTS[g].items.size(); j++) all.push_back({GIFTS[g].items[j].y, 1, (int)g, (int)j});
  for (size_t k = 0; k < walkers.size(); k++) all.push_back({walkers[k].p.y + 8, 0, (int)k, 0});
  std::sort(all.begin(), all.end(), [](auto& a, auto& b) { return a.base < b.base; });
  for (auto& t : all) {
    if (t.kind) {
      const Item& i = GIFTS[t.k].items[t.j]; float s = (now - popped[t.k]) / 360; if (s <= 0) continue;
      s = s >= 1 ? 1 : s < .7f ? s / .7f * 1.15f : 1.15f - (s - .7f) * .5f;
      float half = (i.art == A_HOUSE ? 66 : i.art == A_SUNFLOWERS ? 56 : i.art == A_BUSH || i.art == A_CAN ? 36 : i.art == A_MUSHROOMS ? 32 : 34) / 2.f;
      bool soft = Gfx::wiggle && (i.art == A_DAISIES || i.art == A_TULIPS || i.art == A_SUNFLOWERS);
      Gfx::draw(i.art, i.x, i.y - half * s, {.scale = s, .angle = soft ? (Gfx::frame - 1) * .012f : 0, .depth = -1.5f});
      continue;
    }
    const Walker& w = walkers[t.k]; float j = (now - w.hop) / 1700; j = j >= 0 && j < 1 ? std::abs(std::sin(j * 12.57f)) * (1 - j * .4f) : 0;
    int legs = w.walking || j ? 1 + (int)(now / (w.entering ? 80 : 130) + t.k) % 2 : 0, art = A_BUG_S + (w.bug.c * 4 + w.bug.s) * 3 + legs;
    if (j) Gfx::draw(art, w.p.x, w.p.y + 3, {.scale = .92f, .angle = w.a, .shadow = true, .depth = -2.5f});
    Gfx::draw(art, w.p.x, w.p.y - j * 12, {.angle = w.a, .depth = -2 + j});
  }
  if (has(BUTTERFLIES)) for (int k = 0; k < 2; k++) {
    float t = now / 1000 * (k ? .31f : .24f) + k * 40, x = 200 + 170 * std::sin(t) * std::cos(t * .37f + k), y = 128 + 58 * std::sin(t * 1.7f + k * 2) + 5 * std::sin(t * 9);
    int flap = (int)(now / 130 + k) % 2; Gfx::draw((k ? A_FLY_B0 : A_FLY_A0) + flap, x, y + 14, {.scale = .8f, .shadow = true, .depth = -3});
    Gfx::draw((k ? A_FLY_B0 : A_FLY_A0) + flap, x, y, {.angle = .3f * std::cos(t), .depth = 2});
  }
}
}  // namespace Garden
