#include "demo.h"
#include "board.h"

namespace Demo {
namespace {
constexpr Vec REST{248, 205};
Level level; Board board; Beetle bugs[3], leaving[3]; int count = 0;
struct { Mover pos; bool grip = false; float fade = 0, fadeTo = 0; } hand;
struct { double from = -1; bool win = false; Vec at; } mark;
enum Tag { NONE, WORDS, HEARTS, SCORE, ARROW } tag = NONE; int number = 0; TextId words = T_toast_color; double tapped = -1;
std::vector<int> steps; double blink = -1;
Script script;

Vec home(int k) { return {count > 1 ? 128.f + k * 46 : 140.f, 203}; }
void setup(int page, std::initializer_list<Bug> list) {
  level = Level(); level.cols = 4; level.rows = 3; board = Board(); board.level = &level; board.size = LeafSize::DEMO; board.pitch = 46; board.x = 108; board.y = 14;
  for (int i = 0; i < 12; i++) board.place(i, level.tiles[i] = DEMO_BOARDS[page][i]);
  steps.clear(); tag = NONE; mark.from = -1; count = 0; hand.grip = false; hand.fadeTo = 0; hand.pos.jump(REST);
  for (auto& b : bugs) b.here = false;
  for (auto& b : leaving) b.here = false;
  count = list.size(); int k = 0;
  for (Bug b : list) { bugs[k] = Beetle(); bugs[k].bug = b; bugs[k].here = true; bugs[k].idle = k * 2 + 1; bugs[k].pos.jump(home(k)); k++; }
}
void say(TextId t) { tag = WORDS; words = t; }
void hearts(int n) { tag = HEARTS; number = n; tapped = now; }
void score(int n) { tag = SCORE; number = n; if (n) tapped = now; }

Script reach(Vec p) { hand.grip = false; hand.pos.go(p, 450); hand.fadeTo = 1; co_await wait(620); hand.grip = true; co_await wait(200); }
Script letGo() { hand.grip = false; co_await wait(200); hand.fadeTo = 0; }
Script drag(std::vector<int> way) {
  int from = way[0]; co_await reach(board.center(from));
  board.leaf[from].lifted = true; co_await wait(120);
  for (size_t k = 1; k < way.size(); k++) {
    int to = way[k]; std::swap(level.tiles[from], level.tiles[to]); std::swap(board.leaf[from], board.leaf[to]);
    board.leaf[from].pos.go(board.center(from), 380); board.leaf[to].pos.go(board.center(to), 380); hand.pos.go(board.center(to), 380);
    from = to; co_await wait(430);
  }
  board.leaf[from].lifted = false; co_await letGo();
}
Script bump(int from, int block) {
  co_await reach(board.center(from)); Leaf& l = board.leaf[from]; Vec a = board.center(from), b = board.center(block), p{a.x + (b.x - a.x) * .3f, a.y};
  l.lifted = true; co_await wait(120); l.pos.go(p, 300); hand.pos.go(p, 300); co_await wait(330); board.leaf[block].shake = now; co_await wait(500);
  l.lifted = false; l.pos.go(a, 200); co_await letGo();
}
// Leva a joaninha até a casa e deixa ela andar. lost: quantos corações sobram se ela parar no meio.
Script send(int k, int cell, int lost = -1, bool keepTag = false) {
  Beetle& b = bugs[k]; Vec start = home(k); Route r = Logic::route(level, level.tiles, cell, b.bug);
  co_await reach({start.x + 4, start.y + 6}); b.held = true; co_await wait(100);
  Vec c = board.center(cell); b.pos.go(c, 560); hand.pos.go({c.x + 4, c.y + 6}, 560); co_await wait(620);
  b.held = false; co_await letGo();
  if (lost < 0 && !keepTag) say(r.key == BY_COLOR ? T_toast_color : T_toast_shape);
  b.walking = true;
  for (size_t n = 0; n < r.path.size(); n++) {
    int at = r.path[n]; if (n) b.turn(heading(level, r.path[n - 1], at, b.faceTo));
    b.pos.go(board.center(at), 280, true); board.leaf[at].squash = now; steps.assign(r.path.begin(), r.path.begin() + n + 1);
    co_await wait(300);
    for (int w : Logic::dewNear(level, level.tiles, at)) { board.leaf[w].melt = now; level.tiles[w] = {YELLOW, ROUND, LEAF}; }
  }
  b.walking = false; b.turn(0); mark = {now, r.win, board.center(r.path.back())};
  if (r.win) b.yay = now; else { b.no = now; if (lost >= 0) hearts(lost); }
  co_await wait(r.win ? 900 : 1300);
  for (int i = 0; i < 12; i++) if (board.leaf[i].melt >= 0) board.place(i, level.tiles[i], now);
  mark.from = -1;
  if (r.win) co_await wait(500); else { b.pos.go(start, 300); steps.clear(); co_await wait(350); }
}
Script call(std::vector<Bug> next) {
  co_await reach({272, 208}); tapped = now; co_await letGo();
  for (int k = 0; k < 3; k++) {
    leaving[k] = bugs[k]; Vec p = home(k); leaving[k].pos.go({p.x - 50, p.y}, 300); leaving[k].fadeTo = 0;
    bugs[k].bug = next[k]; bugs[k].pos.jump({p.x + 60, p.y}); bugs[k].pos.go(p, 380); bugs[k].fade = 0; bugs[k].fadeTo = 1;
  }
  co_await wait(420);
}

Script scene(int page) {
  const Bug rT{RED, CLOVER}, pL{PURPLE, MOON}, yM{YELLOW, MAPLE};
  for (;;) {
    switch (page) {
      case 0: setup(page, {rT}); co_await wait(700); co_await drag({5, 6, 2, 3}); co_await wait(250); co_await send(0, 9); break;
      case 1: setup(page, {pL}); co_await wait(700); co_await send(0, 8); break;
      case 2: for (int cell : {8, 11}) { setup(page, {yM}); co_await wait(700); co_await send(0, cell); co_await wait(500); } break;
      case 3: setup(page, {rT}); hearts(3); co_await wait(700); co_await send(0, 9, 2); co_await wait(300); co_await drag({2, 1}); co_await wait(200); co_await send(0, 9, -1, true); break;
      case 4: setup(page, {{GREEN, MOON}}); hearts(3); co_await wait(700); co_await send(0, 8, 2); co_await wait(300); co_await drag({5, 4}); co_await drag({2, 1, 0}); co_await wait(200); co_await send(0, 8, -1, true); break;
      case 5: setup(page, {rT}); co_await wait(600); co_await bump(4, 5); co_await wait(300); co_await send(0, 9); break;
      case 6: {
        setup(page, {rT, pL, yM}); score(0); co_await wait(900); int n = 0;
        for (auto way : std::vector<std::vector<int>>{{5, 6}, {3, 2, 1}, {8, 9}, {7, 11}}) { co_await drag(way); score(++n); co_await wait(750); }
        break;
      }
      default:
        setup(page, {rT, pL, yM}); tag = ARROW; number = 3; co_await wait(1000); co_await call({{GREEN, ROUND}, {RED, MOON}, {YELLOW, CLOVER}}); co_await wait(1500); co_await call({rT, pL, yM}); co_await wait(800);
    }
    co_await wait(1100); blink = now; co_await wait(260);
  }
}
}  // namespace

void stop() { script.stop(); }
void play(int page) { script = scene(page); blink = -1; script.start(); }

void draw() {
  if (!Gfx::eye || Gfx::eye < 0) {  // uma vez por quadro, mesmo com o 3D ligado
    for (auto& b : bugs) updateBeetle(b);
    for (auto& b : leaving) updateBeetle(b);
    hand.fade += (hand.fadeTo - hand.fade) * .25f;
  }
  Gfx::lawn(0, -3);
  Gfx::draw(Gfx::alive(A_SOIL_M), 200, 83);
  board.draw(); if (steps.size()) board.trace(steps, .9f);
  Vec at{290, 205}; float pop = during(tapped, 260); pop = pop < 0 ? 1 : 1 + .2f * std::sin(pop * 3.14f);
  if (tag == WORDS) { Gfx::draw(A_CHIP_170, 262, 205); Gfx::text(Gfx::SMALL, T(words), 262, 197, Gfx::CENTER, Gfx::WHITE, 160); }
  if (tag == HEARTS) for (int k = 0; k < 3; k++) Gfx::draw(Gfx::alive(k < number ? A_HEART : A_HEART_EMPTY), at.x - 32 + k * 31, at.y, {.scale = k == number ? pop : 1});
  if (tag == SCORE) {
    int s = Logic::stars(number, 3);
    for (int k = 1; k <= 3; k++) Gfx::draw(Gfx::alive(s == 4 ? A_STAR_CYAN : k > s ? A_STAR_EMPTY : A_STAR), at.x - 6 + (k - 2) * 22, at.y - 9, {.scale = pop});
    std::string words = number == 1 ? T(T_moves_1) : fmt(T(T_moves_n), number); Gfx::outlined(Gfx::SMALL, words, at.x - 6, at.y + 4);
  }
  if (tag == ARROW) { Gfx::draw(Gfx::alive(A_NEXT), 268, 206, {.scale = pop}); Gfx::draw(A_BADGE, 300, 204); Gfx::text(Gfx::TEXT, fmt("%d", number), 300, 195); }
  for (auto& b : leaving) drawBeetle(b);
  for (auto& b : bugs) drawBeetle(b);
  if (mark.from >= 0) { float t = std::min(1., (now - mark.from) / 200); Gfx::draw(mark.win ? A_CHECK : A_FAIL, std::min(300.f, mark.at.x + 24), std::max(24.f, mark.at.y - 18), {.scale = .4f + .6f * t}); }
  if (hand.fade > .02f) { Vec p = hand.pos.at(); Gfx::draw(hand.grip ? A_HAND_CLOSED : A_HAND_OPEN, p.x + 9, p.y + 13, {.alpha = hand.fade}); }
}
}  // namespace Demo
