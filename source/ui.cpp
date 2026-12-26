#include "ui.h"
#include <3ds.h>
#include <algorithm>
#include <vector>
#include "audio.h"
#include "demo.h"
#include "garden.h"
#include "play.h"

using namespace Gfx;
namespace Ui {
namespace {
Screen now_ = HOME; std::vector<Screen> under; std::vector<std::function<void()>> jobs; double opened = 0;
float ease() { float t = std::clamp<float>((now - opened) / 220, 0, 1); return (1 - t) * (1 - t); }

// ---------- botões ----------
// Cada tela desenha os seus a cada quadro; o toque vale ao levantar a caneta em cima. O direcional anda
// pelos botões e A aperta.
struct Spot { Vec c; float w, h; }; std::vector<Spot> spots, before; int focus = -1; bool fire = false;
bool hit(Vec c, float w, float h) {
  int me = spots.size(); spots.push_back({c, w, h});
  if (focus == me) { float p = 2 + std::sin(now / 160); rect(c.x - w / 2 + 8, c.y + h / 2 - 1, w - 16, 3, C2D_Color32(255, 255, 255, 150 + 40 * p)); }
  auto in_ = [&](Vec p) { return std::abs(p.x - c.x) <= w / 2 && std::abs(p.y - c.y) <= h / 2; };
  bool yes = (in.released && in_(in.pen) && in_(in.from)) || (fire && focus == me);
  if (yes) Audio::play(S_TOQUE);
  return yes;
}
bool pushed(Vec c, float w, float h) { return in.touching && std::abs(in.pen.x - c.x) <= w / 2 && std::abs(in.pen.y - c.y) <= h / 2 && std::abs(in.from.x - c.x) <= w / 2 && std::abs(in.from.y - c.y) <= h / 2; }
bool button(int art, Vec c, const std::string& label, bool wide = true) {
  float w = wide ? 200 : 134, h = wide ? 42 : 38; c.y += ease() * 30; float y = c.y + (pushed(c, w, h) ? 2 : 0);
  draw(alive(art), c.x, y); text(TEXT, label, c.x, y - 14, CENTER, INK, w - 22);
  return hit(c, w, h);
}
bool gold(Vec c, const std::string& s, bool wide = true) { return button(wide ? A_GOLD_L : A_GOLD_M, c, s, wide); }
bool cream(Vec c, const std::string& s, bool wide = true) { return button(wide ? A_CREAM_L : A_CREAM_M, c, s, wide); }
bool coin(int art, Vec c) { draw(alive(art), c.x, c.y + (pushed(c, 46, 50) ? 2 : 0)); return hit(c, 46, 50); }
bool backCoin() { return coin(A_COIN_BACK, {26, 28}) || (in.down & KEY_B); }
void shade() { rect(0, 0, BOT_W, H, C2D_Color32(0x24, 0x1d, 0x10, 166)); }

void moveFocus() {
  fire = (in.down & KEY_A) && focus >= 0 && focus < (int)before.size();
  int dx = !!(in.repeat & KEY_RIGHT) - !!(in.repeat & KEY_LEFT), dy = !!(in.repeat & KEY_DOWN) - !!(in.repeat & KEY_UP);
  if (in.pressed) focus = -1;
  if (before.empty() || now_ == MAP || (now_ == HELP && dx)) return;
  if (focus < 0) { if (dx || dy || (in.down & KEY_A)) { focus = 0; float top = 1e9; for (size_t k = 0; k < before.size(); k++) if (before[k].w > 60 && before[k].c.y < top) { top = before[k].c.y; focus = k; } } return; }
  if (!dx && !dy) return;
  int best = -1; float near = 1e9; Vec a = before[focus].c;
  for (size_t k = 0; k < before.size(); k++) {
    Vec d{before[k].c.x - a.x, before[k].c.y - a.y}; float on = dx ? d.x * dx : d.y * dy, off = std::abs(dx ? d.y : d.x);
    if (on > 4 && on + off * 2 < near) { near = on + off * 2; best = k; }
  }
  if (best >= 0) focus = best;
}

// ---------- telas ----------
void toLevels() {  // volta para os níveis, de onde a pessoa parou
  if (!save.taught) return Play::startTutorial(false);
  if (Play::match().day || !Play::ready() || &Play::match() != &save.game) Play::load(false);
  if (now_ != PLAY) open(PLAY);
  Play::resume();
}
int draws = 0; double nextDraw = 0; bool drawing = false; int shown = 0;  // sorteio do desafio
void openDaily() {
  push(DAILY); int day = today(); shown = Daily::kindOf(day); drawing = save.drawn != day; draws = 0; nextDraw = now + 200;
}
int page = 0; float scroll = 0, speed = 0; int picked = 0; bool dragging = false;
void turnPage(int by) { page = (page + by + DEMOS) % DEMOS; Demo::play(page); }

constexpr float GAP = 60;
Vec node(int i) { return {160 + 92 * std::sin(i * .8f), 206 - i * GAP - (i >= HANDMADE ? 40 : 0)}; }
void center(int i) { scroll = std::max(0.f, 130 - node(i).y); }
void openMap() { push(MAP); picked = Play::match().day ? save.last : std::max<int>(0, Play::match().lv); center(picked); speed = 0; }

void bugsRow(float cx, float y) { const Bug trio[] = {{RED, CLOVER}, {PURPLE, MOON}, {YELLOW, MAPLE}}; for (int k = 0; k < 3; k++) { Beetle b; b.bug = trio[k]; b.here = true; b.idle = k * 1.7f; b.pos.jump({cx + (k - 1) * 80, y}); drawBeetle(b, BugSize::TUTORIAL); } }

void home() {
  lawn(); bugsRow(160, 56 + ease() * -40);
  if (gold({160, 128}, T(T_home_play))) later(toLevels);
  int day = today(); Mark mark = save.dayMark(day);
  if (cream({160, 178}, T(T_daily_today))) later(openDaily);
  float y = 178 + ease() * 30; if (mark.stars) draw(alive(mark.stars == 4 ? A_STAR_CYAN : A_STAR), 254, y - 12); else draw(A_DOT, 254, y - 15);
  if (coin(A_COIN_MENU, {294, 212}) || (in.down & KEY_START)) later([] { push(MENU); });
}
void menu() {
  lawn(); if (backCoin()) later(back);
  if (gold({172, 40}, T(T_choose))) later(openMap);
  if (cream({172, 92}, T(T_help_title))) later([] { push(HELP); page = 0; Demo::play(0); });
  if (cream({172, 144}, T(T_settings_title))) later([] { push(SETTINGS); });
  if (cream({172, 196}, T(T_credits_title))) later([] { push(CREDITS); });
}
void pause() {
  Play::drawBottom(); shade();
  if (gold({160, 38}, T(T_resume)) || (in.down & (KEY_B | KEY_START))) later([] { Audio::play(S_FECHAR); back(); });
  if (Play::teaching()) {
    if (cream({160, 92}, T(T_skip))) later(Play::endTutorial);
    if (cream({160, 146}, T(T_settings_title))) later([] { push(SETTINGS); });
    return;
  }
  if (cream({90, 92}, T(T_restart), false)) later(Play::again);
  if (cream({230, 92}, T(T_choose), false)) later(openMap);
  if (cream({90, 140}, T(T_help_title), false)) later([] { push(HELP); page = 0; Demo::play(0); });
  if (cream({230, 140}, T(T_settings_title), false)) later([] { push(SETTINGS); });
  if (cream({90, 188}, T(T_credits_title), false)) later([] { push(CREDITS); });
  if (cream({230, 188}, T(T_home), false)) later([] { open(HOME); });
}
void win() {
  Play::drawBottom(); shade(); bool daily = Play::match().day;
  if (gold({160, 60}, T(daily ? T_daily_levels : T_next))) later(daily ? std::function<void()>(toLevels) : [] { Play::start(std::min<int>(Play::match().lv + 1, MAX_LEVEL), true); });
  if (cream({160, 114}, T(T_again))) later(Play::again);
  if (cream({160, 168}, T(daily ? T_home : T_choose))) later(daily ? [] { open(HOME); } : openMap);
}
void lose() {
  Play::drawBottom(); shade(); bool daily = Play::match().day;
  if (gold({160, 88}, T(T_retry))) later(Play::again);
  if (cream({160, 142}, T(daily ? T_home : T_choose))) later(daily ? [] { open(HOME); } : openMap);
}
void news() { Play::drawBottom(); shade(); if (gold({160, 120}, T(T_go)) || (in.down & KEY_B)) later([] { Audio::play(S_FECHAR); back(); }); }
void graduate() { Play::drawBottom(); shade(); if (gold({160, 120}, T(T_start))) later(Play::endTutorial); }
void daily() {
  lawn(); if (backCoin()) later(back);
  int day = today(); const Match& m = save.daily; bool done = save.dayMark(day).stars, going = m.exists() && m.day == day && m.moves > 0 && !m.over() && m.hearts > 0;
  bugsRow(160, 70);
  if (drawing) return;
  if (gold({160, 158}, T(done ? T_again : going ? T_resume : T_go))) later([going] { if (going) { Play::load(true); open(PLAY); Play::resume(); } else Play::startDaily(); });
}
void help() {
  lawn(); draw(alive(A_CARD), 160, 66);
  text(TEXT, T((TextId)(T_help_pages_0_1 + page * 3)), 160, 22, CENTER, INK, 236); wrapped(SMALL, T((TextId)(T_help_pages_0_2 + page * 3)), 160, 46, 232);
  for (int k = 0; k < DEMOS; k++) draw(k == page ? A_PAGE_ON : A_PAGE, 160 + (k - (DEMOS - 1) / 2.f) * 15, 137);
  draw(alive(A_NEXT), 60, 137, {.angle = 3.14159f}); draw(alive(A_NEXT), 260, 137);
  if (hit({60, 137}, 60, 38) || (in.repeat & (KEY_LEFT | KEY_L))) turnPage(-1);
  if (hit({260, 137}, 60, 38) || (in.repeat & (KEY_RIGHT | KEY_R))) turnPage(1);
  if (gold({90, 196}, T(T_help_ok), false) || (in.down & KEY_B)) later(back);
  if (cream({230, 196}, T(T_help_tutorial), false)) later([] { Demo::stop(); Play::startTutorial(Play::ready()); });
}
void settings() {
  lawn(); if (backCoin()) later(back);
  auto flag = [](TextId name, bool on) { return fmt("%s: %s", T(name), T(on ? T_settings_yes : T_settings_no)); };
  if (gold({172, 40}, T(T_language))) later([] { lang = (lang + 1) % 3; save.lang = lang; keep(); });
  if (cream({172, 92}, flag(T_settings_music, save.music))) { save.music = !save.music; Audio::setMusic(save.music); keep(); }
  if (cream({172, 144}, flag(T_settings_effects, save.effects))) { save.effects = !save.effects; Audio::effects = save.effects; keep(); }
  if (cream({172, 196}, flag(T_settings_wiggle, save.wiggle))) { save.wiggle = !save.wiggle; wiggle = save.wiggle; keep(); }
}
void credits() { lawn(); bugsRow(160, 90); if (gold({160, 176}, T(T_back)) || (in.down & KEY_B)) later(back); }

void map() {
  int open_ = save.open(), all = std::min(open_ + 8, MAX_LEVEL + 1); float most = std::max(0.f, 60 - node(all - 1).y);
  if (in.touching && in.dragged && !in.pressed) { static float last = 0; if (!dragging) { last = in.pen.y; dragging = true; } speed = in.pen.y - last; scroll += speed; last = in.pen.y; }
  else { dragging = false; scroll += speed; speed *= .93f; }
  circlePosition c; hidCircleRead(&c); if (std::abs(c.dy) > 30) scroll += c.dy * .04f;
  int go = !!(in.repeat & (KEY_DUP | KEY_DRIGHT)) - !!(in.repeat & (KEY_DDOWN | KEY_DLEFT));
  if (go) { picked = std::clamp(picked + go, 0, open_ - 1); center(picked); speed = 0; }
  scroll = std::clamp(scroll, 0.f, most);

  lawn(scroll);
  constexpr u32 EDGE = C2D_Color32(0x8f, 0x6a, 0x3f, 255), DIRT = C2D_Color32(0xdc, 0xb7, 0x83, 255), STEP = C2D_Color32(0xb9, 0x8d, 0x58, 255);
  int first = std::max(0, (int)((scroll - 60) / GAP) - 1), last = std::min(all - 1, first + 7);
  auto along = [&](int k) { int i = k / 6; float f = k % 6 / 6.f; Vec a = node(i), b = node(std::min(i + 1, all - 1)); return Vec{160 + 92 * std::sin(k / 6.f * .8f), a.y + (b.y - a.y) * f + scroll}; };
  for (auto [width, color] : {std::pair{29.f, EDGE}, std::pair{23.f, DIRT}}) for (int k = first * 6; k < last * 6; k++) line(along(k), along(k + 1), width, color);
  for (int k = first * 6; k < last * 6; k += 2) { Vec p = along(k); C2D_DrawCircleSolid(p.x, p.y, 0, 2.2f, STEP); }
  if (all > HANDMADE) { float y = node(HANDMADE).y + scroll + 50; draw(alive(A_SIGN), 160, y); text(TEXT, T(T_endless), 160, y - 13, CENTER, INK, 130); }
  for (int i = first; i <= last; i++) {
    Vec p = node(i); p.y += scroll; bool shut = i >= open_, here = i == picked; Mark best = save.best[i];
    bool press = !shut && pushed(p, 46, 50) && !in.dragged;
    draw(alive(shut ? A_NODE_OFF : here ? A_NODE_GOLD : A_NODE_CREAM), p.x, p.y + (press ? 2 : 0)); text(TEXT, fmt("%d", i + 1), p.x, p.y - 15, CENTER, shut ? C2D_Color32(0x85, 0x75, 0x68, 255) : INK, 34);
    if (shut) draw(A_LOCK, p.x + 19, p.y - 18); else if (best.stars) drawStars(best.stars, p.x, p.y + 23);
    if (here) { float side = p.x > 160 ? -1 : 1; draw(alive(A_NEXT), p.x + side * (42 - 4 * std::abs(std::sin(now / 320))), p.y, {.angle = side > 0 ? 3.14159f : 0}); }
    if (!shut && in.released && !in.dragged && std::abs(in.pen.x - p.x) < 24 && std::abs(in.pen.y - p.y) < 27 && in.pen.y > 0 && !(in.pen.x < 50 && in.pen.y < 54)) { Audio::play(S_TOQUE); later([i] { Play::start(i, true); }); }
  }
  if (in.down & KEY_A) { Audio::play(S_TOQUE); later([] { Play::start(picked, true); }); }
  if (backCoin()) later(back);
}

// ---------- telas de cima ----------
void card(const std::string& title, float y = 52) { y -= ease() * 30; draw(alive(A_CARD), 200, y); text(BIG, title, 200, y - 16, CENTER, INK, 240); }
void gardenNote(float y) {
  int n = save.freed; draw(A_CHIP_290, 200, y); text(SMALL, n == 0 ? T(T_garden_0) : n == 1 ? T(T_garden_1) : fmt(T(T_garden_n), n), 200, y - 8, CENTER, WHITE, 274);
}
void week(float y) {
  int day = today(), first = Daily::monday(day); const char* names = T(T_week);
  for (int k = 0; k < 7; k++) {
    float x = 200 + (k - 3) * 34; int d = first + k; Mark m = save.dayMark(d);
    if (d == day) rect(x - 15, y - 1, 30, 40, C2D_Color32(0xde, 0xb3, 0x4f, 120));
    text(SMALL, std::string(1, names[k]), x, y); draw(alive(m.stars == 4 ? A_STAR_CYAN : m.stars ? A_STAR : A_STAR_EMPTY), x, y + 26, {.alpha = d > day ? .5f : 1});
  }
  int n = save.streak(day); text(SMALL, n == 0 ? T(T_daily_streak_0) : n == 1 ? T(T_daily_streak_1) : fmt(T(T_daily_streak_n), n), 200, y + 40, CENTER, INK, 300);
}
void leaf(int c, int s, float x, float y) { draw(A_LEAF_M + c * 4 + s, x, y); }
void kindArt(int k, float y) {
  switch (k) {
    case 0: text(BIG, "6", 150, y - 16); leaf(GREEN, MAPLE, 190, y); draw(A_HAND_OPEN, 236, y); break;
    case 1: draw(alive(A_HEART), 200, y, {.scale = 1.4f}); break;
    case 2: for (int i = 0; i < 3; i++) leaf(RED, i == 2 ? CLOVER : i, 150 + i * 50, y); break;
    case 3: leaf(GREEN, CLOVER, 150, y); leaf(YELLOW, CLOVER, 200, y); leaf(PURPLE, CLOVER, 250, y); break;
    case 4: text(BIG, "9", 180, y - 16); draw(alive(A_NEXT), 216, y); break;
    case 5: draw(A_DEW_IMG_M, 200, y); break;
    default: leaf(CYAN, ROUND, 150, y); leaf(BLUE, ROUND, 200, y); leaf(PURPLE, ROUND, 250, y);
  }
}
std::string moves(int n) { return n == 1 ? T(T_moves_1) : fmt(T(T_moves_n), n); }
void winTop() {
  const Match& m = Play::match(); int n = Logic::stars(m.moves, m.nbugs), par = m.nbugs; float y = 98 - ease() * 20;
  draw(alive(A_PAPER_T), 200, y); text(BIG, T(T_win_title), 200, y - 82, CENTER, INK, 300);
  std::string score = fmt(T(T_win_score), moves(m.moves).c_str(), par); if (m.record) score += std::string(" ") + T(T_win_record);
  if (m.day) { drawStars(n, 200, y - 34, false, opened + 1250); text(SMALL, score, 200, y - 22, CENTER, INK, 300); week(y); text(SMALL, T(T_daily_tomorrow), 200, y + 60, CENTER, C2D_Color32(0x8a, 0x5a, 0x33, 255), 300); return; }
  drawStars(n, 200, y - 20, true, opened + 1250); text(TEXT, score, 200, y + 14, CENTER, INK, 306);
  std::string goal = n == 4 ? T(T_win_best) : n == 3 ? fmt(T(T_win_cyan), par - 1) : fmt(T(T_win_more), moves(n == 2 ? par : par + 1).c_str(), n + 1);
  wrapped(SMALL, goal, 200, y + 38, 290);
}
void newsTop() {
  News k = newsOf(Play::match().lv); if (!k) return;
  const TextId name[] = {T_go, T_news_block_0, T_news_queue_0, T_news_dew_0, T_news_cyan_0, T_news_blue_0, T_news_endless_0};
  float y = 120 - ease() * 20; draw(alive(A_PAPER_T), 200, y); text(BIG, T(name[k]), 200, y - 82, CENTER, INK, 300); float a = y - 28;
  switch (k) {
    case NEWS_BLOCK: draw(A_BLOCK_IMG_M, 200, a); break;
    case NEWS_DEW: draw(A_DEW_IMG_M, 200, a); break;
    case NEWS_QUEUE: draw(A_BADGE, 182, a); text(TEXT, "3", 182, a - 9); draw(alive(A_NEXT), 218, a); break;
    case NEWS_CYAN: leaf(CYAN, MOON, 176, a); leaf(CYAN, CLOVER, 224, a); break;
    case NEWS_BLUE: leaf(CYAN, MOON, 128, a); leaf(CYAN, CLOVER, 176, a); leaf(BLUE, MOON, 224, a); leaf(BLUE, CLOVER, 272, a); break;
    default: for (int i = 0; i < 5; i++) draw(A_BUG + (i * 4 + i % 4) * 3, 112 + i * 44, a);
  }
  wrapped(SMALL, T((TextId)(name[k] + 1)), 200, y + 2, 296);
}
void creditsTop() {
  constexpr u32 SOFT = C2D_Color32(0x8a, 0x5a, 0x33, 255); draw(alive(A_PAPER_T), 200, 120, {.sy = 1.24f}); float y = 18;
  text(TEXT, T(T_home_by), 200, y, CENTER, SOFT); text(BIG, "Myriall (Mari Fontoura)", 200, y + 17, CENTER, INK, 300); y += 50;
  text(SMALL, T(T_credits_ui), 200, y, CENTER, SOFT); text(SMALL, fmt("Cozy Desk UI, %s Werter", T(T_credits_by)), 200, y + 15); y += 33;
  text(SMALL, T(T_credits_sounds), 200, y, CENTER, SOFT); y += 15 + wrapped(SMALL, fmt("Versilian Community Sample Library, %s Versilian Studios (CC0)", T(T_credits_by)), 200, y + 15, 304) + 3;
  text(SMALL, T(T_credits_fonts), 200, y, CENTER, SOFT); wrapped(SMALL, T(T_credits_fontList), 200, y + 15, 304);
}
}  // namespace

void drawStars(int n, float cx, float cy, bool big, double from) {
  for (int k = 1; k <= 3; k++) {
    float s = 1; bool lit = k <= n || n == 4;
    if (from >= 0 && lit) { float t = (now - from - (k - 1) * 220) / 300; if (t < 0) lit = false; else if (t < 1) s = 1 + .5f * std::sin(t * 3.14f); }
    int art = !lit ? A_STAR_EMPTY : n == 4 ? A_STAR_CYAN : A_STAR; if (big) art += A_STAR_L - A_STAR;
    draw(alive(art), cx + (k - 2) * (big ? 58 : 16), cy + (big && k != 2 ? 5 : 0), {.scale = s * (big ? 1 : .82f)});
  }
}

void later(std::function<void()> f) { jobs.push_back(std::move(f)); }
Screen screen() { return now_; }
static void show(Screen s) { if (now_ == HELP && s != HELP) Demo::stop(); now_ = s; opened = now; focus = -1; before.clear(); }
void open(Screen s) { under.clear(); show(s); }
void push(Screen s) { under.push_back(now_); show(s); }
void back() { Screen s = under.empty() ? HOME : under.back(); if (!under.empty()) under.pop_back(); show(s); }

void update() {
  auto list = std::move(jobs); jobs.clear(); for (auto& f : list) f();
  if (now_ == DAILY && drawing && now > nextDraw) {  // o sorteio passa depressa, vai freando e para no de hoje
    int day = today(), kind = Daily::kindOf(day);
    if (draws++ < 15) { do shown = (shown + 1) % Daily::KINDS; while (shown == kind); Audio::play(S_TROCAR + draws % 6); nextDraw = now + 60 + draws * draws * 1.5; }
    else { shown = kind; drawing = false; opened = now; save.drawn = day; keep(); Audio::play(S_DICA); }
  }
}

void drawBottom() {
  before = std::move(spots); spots.clear();
  if (now_ == PLAY) return Play::drawBottom();
  moveFocus();
  switch (now_) {
    case HOME: return home(); case MENU: return menu(); case MAP: return map(); case PAUSE: return pause(); case WIN: return win(); case LOSE: return lose(); case NEWS: return news();
    case GRADUATE: return graduate(); case DAILY: return daily(); case HELP: return help(); case SETTINGS: return settings(); default: return credits();
  }
}
void drawTop() {
  if (now_ == HELP) return Demo::draw();
  Play::drawTop(now_ == PLAY);
  float up = ease() * 30;
  switch (now_) {
    case HOME:
      draw(A_LOGO, 200, 36 - up, {.depth = 1}); outlined(SMALL, fmt("%s Myriall (Mari Fontoura)", T(T_home_by)), 200, 58 - up); gardenNote(224);
      if (!Audio::ready) { draw(A_CHIP_290, 200, 92); text(SMALL, T(T_nosound), 200, 84, CENTER, WHITE, 274); }
      break;
    case MENU: { card(T(T_menu)); int next = Garden::nextGift(); if (!next || save.freed) { gardenNote(198); draw(A_CHIP_290, 200, 224); text(SMALL, next ? fmt(T(T_garden_next), next) : T(T_garden_full), 200, 216, CENTER, WHITE, 274); } break; }
    case MAP: {
      Mark b = save.best[picked]; float y = 60 - up; draw(alive(A_CARD), 200, y); text(TEXT, fmt(T(T_level), picked + 1), 200, y - 46); text(BIG, titleOf(picked), 200, y - 28, CENTER, INK, 240);
      if (b.stars) { drawStars(b.stars, 200, y + 14); text(SMALL, fmt(T(T_best), moves(b.moves).c_str()), 200, y + 26); } else text(SMALL, T(T_fresh), 200, y + 12);
      int sum = 0, cyan = 0; for (auto& m : save.best) { sum += std::min<int>(3, m.stars); cyan += m.stars == 4; }
      draw(A_CHIP_100, 200, 224); draw(alive(A_STAR), 166, 223, {.scale = .8f}); text(SMALL, fmt("%d", sum), 185, 216, CENTER, WHITE); draw(alive(A_STAR_CYAN), 208, 223, {.scale = .8f}); text(SMALL, fmt("%d", cyan), 227, 216, CENTER, WHITE);
      break;
    }
    case PAUSE:
      card(T(T_pause)); if (!Play::teaching()) { text(SMALL, Play::match().day ? Play::title() : fmt("%s: %s", Play::number().c_str(), Play::title()), 200, 74 - up, CENTER, INK, 240); }
      break;
    case WIN: winTop(); break;
    case LOSE: { const Match& m = Play::match(); draw(alive(A_CARD), 200, 90 - up); text(TEXT, T(m.hearts > 0 ? T_daily_spent : T_lose_0), 200, 50 - up, CENTER, INK, 240); wrapped(SMALL, T(m.day ? T_daily_out : T_lose_1), 200, 76 - up, 236); break; }
    case NEWS: newsTop(); break;
    case GRADUATE: draw(alive(A_CARD), 200, 90 - up); text(BIG, T(T_great), 200, 42 - up); wrapped(SMALL, tr(TUTORIAL_END), 200, 76 - up, 236); break;
    case DAILY: {
      draw(alive(A_PAPER_T), 200, 118, {.sy = 1.2f}); text(TEXT, T(T_daily_name), 200, 18, CENTER, C2D_Color32(0x8a, 0x5a, 0x33, 255));
      kindArt(shown, 62); text(TEXT, drawing ? T(T_daily_drawing) : tr(DAILY_TEXT[shown].title), 200, 88, CENTER, INK, 300); text(SMALL, drawing ? T(T_daily_wait) : tr(DAILY_TEXT[shown].rule), 200, 108, CENTER, INK, 300); week(136); break;
    }
    case SETTINGS: card(T(T_settings_title)); break;
    case CREDITS: creditsTop(); break;
    default: break;
  }
  if (now_ != PLAY) Bits::draw(Bits::TOP);
}
}  // namespace Ui
