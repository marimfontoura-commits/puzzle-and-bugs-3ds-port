#include "play.h"
#include <3ds.h>
#include "audio.h"
#include "garden.h"
#include "ui.h"

const char* titleOf(int lv) { return tr(lv < HANDMADE ? LEVELS[lv].title : ENDLESS_TITLES[(lv + 1) % 100]); }
News newsOf(int lv) { return lv < HANDMADE ? LEVELS[lv].news : lv == HANDMADE ? NEWS_ENDLESS : NO_NEWS; }

namespace Play {
namespace {
constexpr float STEP = 230; constexpr Vec TRAY{241, 120}, QUEUE{297, 196};
Level lv; Match lesson; Match* m = &save.game; Board board; Beetle bugs[MAX_BUGS], gone;
bool busy = false; int run = 0;
Script script, handScript;

struct { enum Kind { NONE, LEAF, BUG } kind = NONE; int at = -1, bug = -1, was = -1; Vec p; bool keys = false; Tile before[MAX_CELLS]; } drag;
int selected = -1, cursor = -1; double sway = 0;
std::string toastText; double toastUntil = 0;
struct { double from = -1; bool win = false; Vec at; } mark;
struct Spark { Vec p; double at; }; std::vector<Spark> sparks;
double heartLost = -1, movesPop = -1, queuePop = -1, shook = -1;

// tutorial
struct { bool on = false, back = false; int n = 0; } tutor;
const Lesson& step() { return LESSONS[tutor.n]; }
struct { Mover pos; bool show = false, grip = false; float fade = 0; int ghost = -1; } hand; int shownAt = -1;

// ---------- o que vale agora ----------
void toast(const std::string& s, float ms = 2200) { toastText = s; toastUntil = now + ms; }
int count() { return m->nbugs; }
std::vector<int> seen() { std::vector<int> v; for (int s : m->slots) if (s >= 0) v.push_back(s); return v; }
Vec home(int i) { int k = 0; for (int s = 0; s < SLOTS; s++) if (m->slots[s] == i) k = s; return {TRAY.x, tutor.on ? TRAY.y : TRAY.y + (k - 1) * 62}; }
bool inWay(int i) { for (int w : step().way) if (w == i) return true; return false; }
bool allowed(int i) { return !tutor.on || step().open || (step().bug >= 0 ? i == step().cell : inWay(i)); }
bool openCell(int i) { return i >= 0 && i < lv.size() && m->tiles[i].free() && allowed(i); }
bool entry(int i) { return i >= 0 && lv.entry(i) && openCell(i) && !(tutor.on && step().way[0] >= 0); }
bool spent() { return !tutor.on && lv.limit && m->moves >= lv.limit; }
bool stuck() {
  if (!spent() || m->over()) return false;
  for (int i = 0; i < count(); i++) if (!m->done[i] && Logic::canCross(lv, m->tiles, m->bugs[i])) return false;
  return true;
}
void store() { if (!tutor.on) { save.onDaily = m->day != 0; keep(); } }
int goal() { if (step().cell >= 0) return step().cell; int g = -1; for (int w : step().way) if (w >= 0) g = w; return g; }
BugSize bugSize() { return tutor.on ? BugSize::TUTORIAL : BugSize::GAME; }

void showHand(bool soon = false);
void spotlight() {
  if (!tutor.on) return;
  int hold = drag.kind == drag.LEAF ? drag.at : step().way[0];
  for (int i = 0; i < 9; i++) { bool lit = step().open || i == hold; for (int l : step().lit) lit = lit || l == i; board.leaf[i].dim = !lit; }
}
void teach(int n) { tutor.n = n; spotlight(); showHand(); }

// ---------- começo ----------
void lay(bool born) {
  board = Board(); board.level = &lv; board.size = tutor.on ? LeafSize::TUTORIAL : LeafSize::GAME;
  board.pitch = tutor.on ? 62 : 38; board.x = 4; board.y = tutor.on ? 27 : 6;
  for (int i = 0; i < lv.size(); i++) board.place(i, m->tiles[i], born ? now + (lv.col(i) + lv.row(i)) * 35 : -1);
  for (int i = 0; i < count(); i++) { bugs[i] = Beetle(); bugs[i].bug = m->bugs[i]; bugs[i].idle = i * 1.7f; }
  int k = 0;
  for (int i : seen()) { bugs[i].here = true; Vec h = home(i); bugs[i].pos.jump(h); if (born) { bugs[i].pos.jump({h.x + 90, h.y}); bugs[i].pos.go(h, 420 + k * 90); bugs[i].fade = 0; } k++; }
  gone.here = false; drag.kind = drag.NONE; selected = cursor = -1; busy = false; mark.from = -1; sparks.clear(); Bits::clear(); toastUntil = 0; sway = now + 9000;
}
void begin() {
  m->moves = m->record = 0; m->hearts = lv.hearts; m->nbugs = lv.nbugs;
  std::copy(lv.tiles, lv.tiles + MAX_CELLS, m->tiles); std::copy(lv.bugs, lv.bugs + MAX_BUGS, m->bugs); std::fill(m->done, m->done + MAX_BUGS, 0);
  int show = tutor.on ? 1 : SLOTS;
  for (int s = 0; s < SLOTS; s++) m->slots[s] = s < show ? s : -1;
  m->nqueue = lv.nbugs - show; for (int k = 0; k < m->nqueue; k++) m->queue[k] = show + k;
  store(); lay(true); Audio::play(S_NASCER + 2);
}
void leave() { script.stop(); handScript.stop(); hand.show = false; shownAt = -1; run++; if (tutor.on) { tutor.on = false; save.taught = 1; keep(); } }
void setLevel(int i) {
  if (i >= HANDMADE) { static int made = -1; static Level kept; if (made != i) { kept = Endless::make(i + 1); made = i; } lv = kept; return; }
  const Handmade& h = LEVELS[i]; lv = Level(); lv.n = i + 1; lv.nbugs = h.nbugs; lv.ncolors = h.ncolors;
  std::copy(h.bugs, h.bugs + MAX_BUGS, lv.bugs); std::copy(h.colors, h.colors + COLORS, lv.colors); std::copy(h.tiles, h.tiles + MAX_CELLS, lv.tiles);
}

// ---------- arrastar folhas ----------
// A folha segurada troca de lugar com cada casa por onde passa. Sem tempo, e sem volta ao soltar.
void swapTo(int i) {
  int from = drag.at;
  std::swap(m->tiles[from], m->tiles[i]); std::swap(board.leaf[from], board.leaf[i]);
  Leaf& l = board.leaf[from]; l.pos.go(board.center(from), 130); l.turn = now; l.side = i > from ? 1 : -1;
  drag.at = i; spotlight(); static int k = 0; Audio::play(S_TROCAR + k++ % 6);
}
void moveLeaf(Vec p) {
  const float z = board.pitch / 69, w = lv.cols * board.pitch, h = lv.rows * board.pitch;
  p.x = std::clamp(p.x, board.x + 12 * z, board.x + w - 12 * z); p.y = std::clamp(p.y, board.y + 12 * z, board.y + h - 12 * z);
  Vec a = drag.p; int n = std::max(1, (int)std::ceil(std::hypot(p.x - a.x, p.y - a.y) / (7 * z)));
  for (int k = 1; k <= n; k++) {
    Vec q{a.x + (p.x - a.x) * k / n, a.y + (p.y - a.y) * k / n}; int i = board.cellAt(q);
    if (i < 0 || i == drag.at) continue;
    Vec c = board.center(i);  // os cantos das casas não contam, para a diagonal sair com facilidade
    if (std::hypot(q.x - c.x, q.y - c.y) >= 36 * z) continue;
    auto way = Logic::slide(lv, m->tiles, drag.at, i);
    if (std::all_of(way.begin(), way.end(), openCell)) for (int s : way) swapTo(s);
  }
  Leaf& l = board.leaf[drag.at]; l.tilt = std::clamp(l.tilt * .7f + (p.x - a.x) * 2.2f, -16.f, 16.f);
  drag.p = p;
  // A folha não larga a sua casa: encosta no obstáculo em vez de passar por cima dele.
  Vec c = board.center(drag.at); int x = lv.col(drag.at); float dx = p.x - c.x, dy = p.y - c.y; int sx = dx < 0 ? -1 : 1, sy = dy < 0 ? -1 : 1;
  auto stop = [&](float d, int side, bool edge) { return std::min(d, (edge || openCell(side) ? 48 : 14) * z); };
  int down = drag.at + sy * lv.cols;
  l.pos.jump({c.x + sx * stop(std::abs(dx), drag.at + sx, x + sx < 0 || x + sx >= lv.cols), c.y + sy * stop(std::abs(dy), down, down < 0 || down >= lv.size())});
}
void holdLeaf(int i, bool keys) {
  drag.kind = drag.LEAF; drag.at = i; drag.keys = keys; drag.p = board.center(i); std::copy(m->tiles, m->tiles + MAX_CELLS, drag.before);
  board.leaf[i].held = true; Audio::play(S_PEGAR); showHand();
}
void giveUp();
void leafTaught(bool moved);
void dropLeaf() {
  Leaf& l = board.leaf[drag.at]; l.held = false; l.tilt = 0; l.pos.go(board.center(drag.at), 130); l.squash = now; drag.kind = drag.NONE;
  bool moved = !std::equal(m->tiles, m->tiles + lv.size(), drag.before);
  if (tutor.on) return leafTaught(moved);
  if (!moved) return;  // levar a folha e trazer de volta não conta
  m->moves++; movesPop = now; Audio::play(S_SOLTAR); store(); if (stuck()) giveUp();
}
void bump(int i) { board.leaf[i].shake = now; Audio::play(S_BLOCO); toast(T(m->tiles[i].o == DEW ? T_toast_dew : T_toast_block)); }
void refuse() { Audio::play(S_BLOCO); toast(T(T_daily_spent)); }

// ---------- joaninhas ----------
int color(int i) { return m->bugs[i].c; }
void pick(int i) { if (selected >= 0) bugs[selected].selected = false; selected = i; if (i >= 0) bugs[i].selected = true; }
void goHome(int i) { bugs[i].pos.go(home(i), 250); bugs[i].turn(0); }
void enter(int i) { Vec h = home(i); Beetle& b = bugs[i]; b.here = true; b.fade = 0; b.fadeTo = 1; b.pos.jump({h.x, h.y + 60}); b.pos.go(h, 420); }

// Tira as folhas destas casas e sorteia outras no lugar.
void regrow(const std::vector<int>& empty) {
  if (tutor.on) { int n = 0; for (int i = 0; i < count(); i++) n += m->done[i]; if (n < 3) std::copy(TUTORIAL_BOARDS[n], TUTORIAL_BOARDS[n] + 9, m->tiles); return; }
  std::vector<Bug> list; int shown = 0;
  for (int i : seen()) { list.push_back(m->bugs[i]); shown++; }
  for (int k = 0; k < m->nqueue; k++) list.push_back(m->bugs[m->queue[k]]);
  for (int c : empty) m->tiles[c] = {0, 0, HOLE};
  // No desafio do dia, as folhas novas também são as mesmas para quem fizer as mesmas jogadas.
  if (m->day) Logic::seed(m->day * 911 + list.size() * 31 + m->hearts);
  Logic::refill(lv, m->tiles, list, shown);
  Logic::seed(svcGetSystemTick());
}
void sprout(const std::vector<int>& list) {
  for (size_t k = 0; k < list.size(); k++) board.place(list[k], m->tiles[list[k]], now + k * 50);
  if (list.size()) Audio::play(S_NASCER + (list.size() < 5 ? 0 : list.size() < 8 ? 1 : 2));
}
void record() {
  int stars = Logic::stars(m->moves, count());
  Mark next{(uint16_t)m->moves, (uint8_t)stars}, old = m->day ? save.dayMark(m->day) : save.best[m->lv];
  m->record = old.stars && m->moves < old.moves;
  if (old.stars && m->moves >= old.moves) return;
  if (m->day) save.days[m->day % DAYS] = {m->day, next}; else save.best[m->lv] = next;
}
void giveUp() { busy = true; script = [](int me) -> Script { co_await wait(700); if (me == run) { busy = false; Ui::later([] { Audio::play(S_PERDEU); Audio::duck(1200); Ui::open(Ui::LOSE); }); } }(run); script.start(); }
void won() {
  int n = Logic::stars(m->moves, count());
  Audio::play(S_VENCEU); Audio::duck(2200); for (int k = 0; k < std::min(n, 3); k++) Audio::play(S_ESTRELA + (n == 4 ? 3 : 0) + k, 1, 1250 + k * 220);
  Garden::party(); Bits::rain(Bits::TOP, 24); Ui::open(Ui::WIN);
}

Script succeed(int i, Route r, std::vector<int> melted) {
  Beetle& b = bugs[i]; Vec end = board.center(r.path.back());
  mark = {now, true, end}; Audio::play(S_CHEGOU + color(i)); Audio::duck(); b.yay = now; b.turn(0);
  Bits::burst(Bits::BOTTOM, end, {Bits::PETAL, Bits::HEART, Bits::PETAL, Bits::NOTE}, 18, 70, 24);
  co_await wait(850);
  // Ela sai por cima desta tela e chega ao jardim, na outra.
  mark.from = -1; gone = b; gone.walking = true; gone.pos.go({end.x, -34}, 420, true); b.here = false;
  for (size_t k = 0; k < r.path.size(); k++) { board.leaf[r.path[k]].gone = now + k * 60; board.walked[r.path[k]] = -1; sparks.push_back({board.center(r.path[k]), now + k * 60}); Audio::play(S_FOLHA + std::min<int>(k, 8), 1, k * 60 + 1); }
  // O estado muda de uma vez só; a animação vem depois.
  std::vector<int> empty = r.path; empty.insert(empty.end(), melted.begin(), melted.end());
  m->done[i] = 1; int slot = 0; while (m->slots[slot] != i) slot++;
  if (m->nqueue) {
    int last = tutor.on ? 0 : SLOTS - 1; for (; slot < last; slot++) m->slots[slot] = m->slots[slot + 1];
    m->slots[last] = m->queue[0]; std::copy(m->queue + 1, m->queue + m->nqueue, m->queue); m->nqueue--; queuePop = now;
  } else m->slots[slot] = -1;
  bool over = m->over(); std::vector<int> fresh = empty;
  if (tutor.on && !over) { fresh.clear(); for (int c = 0; c < 9; c++) { fresh.push_back(c); if (board.leaf[c].gone < 0) board.leaf[c].gone = now; } }
  if (!(tutor.on && over)) regrow(empty);
  if (over && !tutor.on) record();
  int gift = Garden::welcome(m->bugs[i], end.x); if (tutor.on) keep(); else store();
  co_await wait(r.path.size() * 60 + 380);
  gone.here = false; sparks.clear();
  if (tutor.on && over) fresh.clear();
  sprout(fresh);
  for (int k : seen()) if (bugs[k].here) goHome(k); else enter(k);
  if (gift >= 0) { toast(fmt(T(T_garden_new), T((TextId)gift)), 3600); Audio::play(S_DICA, 1, 400); }
  co_await wait(fresh.size() * 50 + (over && gift >= 0 ? 1300 : 400));
  busy = false;
  if (tutor.on) { if (over) Ui::later([] { Audio::play(S_VENCEU); Audio::duck(2200); Garden::party(); Bits::rain(Bits::TOP, 24); Ui::open(Ui::GRADUATE); }); else teach(tutor.n + 1); }
  else if (over) Ui::later(won);
  else if (stuck()) Ui::later([] { Audio::play(S_PERDEU); Ui::open(Ui::LOSE); });
}
Script fail(int i, Route r, std::vector<int> melted) {
  Beetle& b = bugs[i]; mark = {now, false, board.center(r.path.back())}; b.no = now; Audio::play(S_PAROU + color(i)); Audio::duck(); shook = now;
  if (!tutor.on) { m->hearts--; heartLost = now; Bits::burst(Bits::TOP, {200.f + (m->hearts - lv.hearts / 2) * 30, 20}, {Bits::HEART}, 5, 26, 8); }
  if (melted.size() && !tutor.on) regrow(melted);
  store();
  bool mix = Logic::mixed(lv, m->tiles, r, m->bugs[i]); float read = mix ? 2300 : 1150;
  toast(T(mix ? T_toast_mixed : T_toast_stop), read + 150);
  co_await wait(read);
  mark.from = -1; std::fill(board.walked, board.walked + MAX_CELLS, -1); goHome(i); sprout(melted);
  co_await wait(melted.size() ? 600 : 280);
  busy = false;
  if (tutor.on) showHand(true); else if (m->hearts <= 0 || stuck()) Ui::later([] { Audio::play(S_PERDEU); Audio::duck(1500); Ui::open(Ui::LOSE); });
}
Script cross(int i, Route r) {
  Beetle& b = bugs[i]; b.walking = true; std::vector<int> melted;
  toast(T(r.key == BY_COLOR ? T_toast_color : T_toast_shape), 60000);
  for (size_t k = 0; k < r.path.size(); k++) {
    int c = r.path[k]; if (k) b.turn(heading(lv, r.path[k - 1], c, b.faceTo));
    b.pos.go(board.center(c), STEP, true); b.hop = now; board.walked[c] = now; board.leaf[c].dim = false; board.leaf[c].squash = now + STEP * .7;
    int note = std::min<int>(k, 12); Audio::play(S_PASSO + note); Audio::play(S_SILABA + color(i) * 13 + note);
    co_await wait(STEP + 20);
    for (int d : Logic::dewNear(lv, m->tiles, c)) if (std::find(melted.begin(), melted.end(), d) == melted.end()) {
      melted.push_back(d); board.leaf[d].melt = now; Audio::play(S_ORVALHO); Bits::burst(Bits::BOTTOM, board.center(d), {Bits::DROP}, 7, 26, 14);
    }
  }
  b.walking = false; toastUntil = 0;
  if (r.win) co_await succeed(i, r, melted); else co_await fail(i, r, melted);
}
void release(int i, int cell) {
  Beetle& b = bugs[i]; b.held = false;
  if (!entry(cell)) { Audio::play(S_VOLTA + color(i)); return goHome(i); }
  Route r = Logic::route(lv, m->tiles, cell, m->bugs[i]);
  if (!r.ok) {  // nem cor, nem forma: não vale como tentativa
    goHome(i); b.no = now; Audio::play(S_RECUSA + color(i));
    return toast(T(lv.only == BY_COLOR ? T_daily_only_c : lv.only == BY_SHAPE ? T_daily_only_s : T_toast_wrong));
  }
  busy = true; showHand(); script = cross(i, r); script.start();
}
// A bandeja anda e quem estava na fila entra.
Script nextBugs() {
  pick(-1); busy = true; std::vector<int> all(m->queue, m->queue + m->nqueue), old = seen(); all.insert(all.end(), old.begin(), old.end());
  for (int s = 0; s < SLOTS; s++) m->slots[s] = s < (int)all.size() ? all[s] : -1;
  m->nqueue = std::max<int>(0, all.size() - SLOTS); for (int k = 0; k < m->nqueue; k++) m->queue[k] = all[SLOTS + k];
  store(); queuePop = now; Audio::play(S_FILA); auto fresh = seen();
  for (int i : old) if (std::find(fresh.begin(), fresh.end(), i) == fresh.end()) { Vec p = bugs[i].pos.at(); bugs[i].pos.go({p.x, p.y - 70}, 300); bugs[i].fadeTo = 0; }
  for (int i : fresh) if (std::find(old.begin(), old.end(), i) != old.end()) goHome(i); else enter(i);
  co_await wait(460);
  for (int i : old) if (std::find(fresh.begin(), fresh.end(), i) == fresh.end()) bugs[i].here = false;
  busy = false;
}

// ---------- a mãozinha do tutorial ----------
// Repete o gesto do passo até a pessoa começar o seu. Na jogada livre, só aparece quando ela demora ou erra.
Script demonstrate(int bug, int cell, std::vector<int> way, float delay) {
  if (delay) co_await wait(delay);
  hand.ghost = -1;
  for (;;) {
    hand.show = false; hand.grip = false; hand.pos.jump(way.size() ? board.center(way[0]) : home(bug));
    co_await wait(480); hand.show = true; co_await wait(520); hand.grip = true;
    if (way.empty()) { hand.ghost = bug; co_await wait(260); hand.pos.go(board.center(cell), 1100); co_await wait(1450); hand.ghost = -1; hand.grip = false; co_await wait(300); hand.show = false; co_await wait(500); continue; }
    shownAt = way[0]; board.leaf[way[0]].lifted = true; co_await wait(260);
    for (size_t k = 1; k < way.size(); k++) {
      shownAt = way[k]; hand.pos.go(board.center(way[k]), 400); board.leaf[way[0]].pos.go(board.center(way[k]), 400); board.leaf[way[k]].pos.go(board.center(way[k - 1]), 400);
      co_await wait(470);
    }
    hand.grip = false; board.leaf[way[0]].lifted = false; co_await wait(1300); hand.show = false;
    shownAt = way[0]; for (int i : way) board.leaf[i].pos.go(board.center(i), 300);
  }
}
void showHand(bool soon) {
  handScript.stop(); hand.show = hand.grip = false; hand.ghost = -1;
  if (shownAt >= 0) { shownAt = -1; for (int i = 0; i < lv.size(); i++) { board.leaf[i].lifted = false; if (!board.leaf[i].held) board.leaf[i].pos.go(board.center(i), 130); } }
  if (!tutor.on || busy || drag.kind != drag.NONE) return;
  const Lesson& s = step(); std::vector<int> way;
  if (!s.open) {
    for (int w : s.way) if (w >= 0) way.push_back(w);
    handScript = demonstrate(s.bug, s.cell, way, 0);
  } else {
    int cell = -1; for (int c = 6; c < 9; c++) if (cell < 0 && Logic::route(lv, m->tiles, c, m->bugs[s.bug]).win) cell = c;
    if (cell < 0) { if (std::equal(m->tiles, m->tiles + 9, TUTORIAL_BOARDS[s.bug])) { for (int w : s.hint) if (w >= 0) way.push_back(w); } else way = Logic::nudge(lv, m->tiles, m->bugs[s.bug]); if (way.empty()) return; }
    handScript = demonstrate(s.bug, cell, way, soon ? 700 : 12000);
  }
  handScript.start();
}
void wave() { showHand(); Audio::play(S_DICA); }  // mexeu onde não era: recomeça o gesto
void leafTaught(bool) {
  if (step().open) { Audio::play(S_SOLTAR); return showHand(); }
  if (drag.at == goal()) { Audio::play(S_DICA); return teach(tutor.n + 1); }
  // Parou antes da casa marcada: as folhas voltam e a mãozinha mostra de novo.
  Board old = board;
  for (int i = 0; i < 9; i++) for (int j = 0; j < 9; j++) if (drag.before[i] == m->tiles[j]) { board.leaf[i] = old.leaf[j]; board.leaf[i].pos.go(board.center(i), 200); }
  std::copy(drag.before, drag.before + MAX_CELLS, m->tiles); spotlight(); showHand();
}

// ---------- caneta e botões ----------
void penDown() {
  if (drag.kind != drag.NONE) { if (!drag.keys) return; dropLeaf(); }
  cursor = -1; Vec p = in.pen; int hit = -1;
  for (int i : seen()) { Vec c = bugs[i].pos.at(); if (std::abs(p.x - c.x) < 34 && std::abs(p.y - c.y) < (tutor.on ? 44 : 31)) hit = i; }
  if (hit >= 0) {
    if (tutor.on && step().way[0] >= 0) return wave();
    drag.kind = drag.BUG; drag.bug = hit; drag.was = selected; drag.keys = false; pick(-1); bugs[hit].held = true; Audio::play(S_OI + color(hit)); showHand(); return;
  }
  int i = board.cellAt(p);
  if (selected >= 0) { int b = selected; pick(-1); return i >= 0 ? release(b, i) : void(); }
  if (i < 0) return;
  if (i == shownAt && step().way[0] >= 0) i = step().way[0];  // pegou a folha no meio da demonstração
  if (tutor.on && !step().open && i != step().way[0]) return wave();
  if (!m->tiles[i].free()) return bump(i);
  if (spent()) return refuse();
  holdLeaf(i, false); moveLeaf(p);
}
void penUp() {
  if (drag.kind == drag.LEAF) { dropLeaf(); if (tutor.on && !handScript.running()) showHand(); return; }
  int i = drag.bug; drag.kind = drag.NONE; bugs[i].held = false;
  if (!in.dragged) { goHome(i); pick(drag.was == i ? -1 : i); showHand(); return; }  // toque simples: escolhe a joaninha, depois a folha
  release(i, board.cellAt(in.pen, 16)); showHand();
}
void keys() {
  int dx = !!(in.repeat & KEY_RIGHT) - !!(in.repeat & KEY_LEFT), dy = !!(in.repeat & KEY_DOWN) - !!(in.repeat & KEY_UP);
  if (dx || dy) {
    int c = lv.cols;
    if (cursor < 0) { cursor = lv.rows / 2 * c + c / 2; return; }
    if (selected >= 0) { int i = cursor + dx; while (dx && i < lv.size() && lv.entry(i) && !entry(i)) i += dx; if (dx && entry(i)) cursor = i; return; }
    for (auto [a, b] : {std::pair{dx, 0}, std::pair{0, dy}}) {
      if (!a && !b) continue;
      int x = lv.col(cursor) + a, y = lv.row(cursor) + b, i = y * c + x;
      if (x < 0 || y < 0 || x >= c || y >= lv.rows) continue;
      if (drag.kind == drag.LEAF) { if (!openCell(i)) { if (!tutor.on) bump(i); continue; } swapTo(i); board.leaf[i].pos.go(board.center(i), 90); }
      cursor = i;
    }
  }
  if (in.down & KEY_A) {
    if (drag.kind == drag.LEAF) dropLeaf();
    else if (selected >= 0) { int b = selected, c = cursor; if (c < 0) return; pick(-1); release(b, c); }
    else if (cursor >= 0) {
      if (tutor.on && !step().open && cursor != step().way[0]) wave(); else if (!m->tiles[cursor].free()) bump(cursor); else if (spent()) refuse(); else holdLeaf(cursor, true);
    }
  } else if ((in.down & KEY_Y) && drag.kind == drag.NONE && !(tutor.on && step().way[0] >= 0)) {  // a próxima joaninha da bandeja
    auto list = seen(); if (list.empty()) return;
    auto at = std::find(list.begin(), list.end(), selected); int next = at == list.end() || at + 1 == list.end() ? list[0] : at[1];
    pick(next); Audio::play(S_OI + color(next)); int x = cursor < 0 ? lv.cols / 2 : lv.col(cursor), best = -1;
    for (int i = (lv.rows - 1) * lv.cols; i < lv.size(); i++) if (entry(i) && (best < 0 || std::abs(lv.col(i) - x) < std::abs(lv.col(best) - x))) best = i;
    cursor = best;
  } else if ((in.down & KEY_X) && drag.kind == drag.NONE && m->nqueue && !tutor.on) { script = nextBugs(); script.start(); }
  else if (in.down & KEY_B) {
    if (drag.kind == drag.LEAF) dropLeaf(); else if (selected >= 0) pick(-1); else Ui::later([] { Audio::play(S_ABRIR); Ui::push(Ui::PAUSE); });
  }
}
bool near(Vec c, float w, float h) { return std::abs(in.pen.x - c.x) < w && std::abs(in.pen.y - c.y) < h; }
}  // namespace

// ---------- de fora ----------
Match& match() { return *m; }
const Level& level() { return lv; }
bool teaching() { return tutor.on; }
bool ready() { return m->exists() && lv.nbugs; }
const char* title() { return tutor.on ? "Tutorial" : m->day ? tr(DAILY_TEXT[Daily::kindOf(m->day)].title) : titleOf(m->lv); }
std::string number() { return m->day ? T(T_daily_short) : fmt(T(T_level), m->lv + 1); }

void start(int i, bool news) {
  leave(); save.last = i; m = &save.game; m->lv = i; m->day = 0; setLevel(i); begin(); Ui::open(Ui::PLAY);
  if (news && newsOf(i)) { Audio::play(S_ABRIR); Ui::push(Ui::NEWS); }
}
void startDaily() { leave(); int day = today(); m = &save.daily; m->day = day; m->lv = -1; lv = Daily::at(day); begin(); Ui::open(Ui::PLAY); }
void again() { if (m->day) { int day = m->day; leave(); lv = Daily::at(day); begin(); Ui::open(Ui::PLAY); } else start(m->lv, false); }
void load(bool daily) {
  leave(); m = daily ? &save.daily : &save.game;
  if (!m->exists()) return start(save.last, false);
  if (m->day) lv = Daily::at(m->day); else setLevel(m->lv);
  store(); lay(false);
}
void startTutorial(bool back) {
  leave(); tutor = {true, back, 0}; m = &lesson; *m = Match(); lv = Level(); lv.cols = lv.rows = 3; lv.nbugs = 3; lv.ncolors = 4;
  for (int c = 0; c < 4; c++) lv.colors[c] = c;
  std::copy(TUTORIAL_BUGS, TUTORIAL_BUGS + 3, lv.bugs); std::copy(TUTORIAL_BOARDS[0], TUTORIAL_BOARDS[0] + 9, lv.tiles);
  begin(); teach(0); Ui::open(Ui::PLAY);
}
void endTutorial() { bool back = tutor.back; leave(); if (back && (save.onDaily ? save.daily : save.game).exists()) { load(save.onDaily); Ui::open(Ui::PLAY); resume(); } else start(save.last, false); }
void resume() {
  if (tutor.on || busy) return;
  if (m->over()) Ui::open(Ui::WIN); else if (m->hearts <= 0 || stuck()) Ui::open(Ui::LOSE);
}

void update(bool active) {
  for (int i = 0; i < count(); i++) updateBeetle(bugs[i]);
  updateBeetle(gone); hand.fade += ((hand.show ? 1 : 0) - hand.fade) * .25f;
  if (now > sway && !busy && drag.kind == drag.NONE && !tutor.on) { sway = now + 14000; if (Gfx::wiggle) for (int i = 0; i < lv.size(); i++) board.leaf[i].sway = now + (lv.col(i) + lv.row(i)) * 60; }
  if (!active) { if (drag.kind == drag.LEAF) dropLeaf(); else if (drag.kind == drag.BUG) { bugs[drag.bug].held = false; goHome(drag.bug); drag.kind = drag.NONE; } return; }
  if (in.released && drag.kind != drag.NONE && !drag.keys) return penUp();
  if (in.touching && !in.pressed) {
    if (drag.kind == drag.LEAF && !drag.keys) moveLeaf(in.pen);
    else if (drag.kind == drag.BUG && in.dragged) bugs[drag.bug].pos.jump(in.pen);
    return;
  }
  if (busy) return;
  if ((in.pressed && near({297, 28}, 24, 27)) || (in.down & KEY_START)) return Ui::later([] { Audio::play(S_ABRIR); Ui::push(Ui::PAUSE); });
  if (in.pressed && !tutor.on && near({297, 82}, 24, 26)) return Ui::later([] { Audio::play(S_TOQUE); Ui::open(Ui::HOME); });
  if (in.pressed && !tutor.on && m->nqueue && drag.kind == drag.NONE && near({QUEUE.x, QUEUE.y - 18}, 26, 40)) { script = nextBugs(); script.start(); return; }
  if (in.pressed) penDown(); else keys();
}

void drawBottom() {
  float shake = shaking(shook) * .7f;
  Gfx::lawn();
  if (tutor.on) Gfx::draw(Gfx::alive(A_SOIL_L), 97 + shake, 120, {.dark = step().open ? 0 : .3f}); else Gfx::draw(Gfx::alive(A_SOIL), 99 + shake, 120);
  board.draw(shake, drag.kind == drag.LEAF ? drag.at : -1);

  int holding = drag.kind == drag.BUG ? drag.bug : selected, over = drag.kind == drag.BUG ? (in.dragged ? board.cellAt(in.pen, 16) : -1) : cursor;
  float k = board.pitch / (tutor.on ? 60 : 36), pulse = .55f + .05f * std::sin(now / 130);
  for (int i = 0; i < lv.size(); i++) {
    bool target = tutor.on && !step().open && !busy && i == goal();
    if (!target && !(holding >= 0 && entry(i))) continue;
    Vec c = board.center(i); Gfx::draw(tutor.on ? A_CELL_L : A_CELL, c.x, c.y, {.scale = k * (.97f + .03f * (float)std::sin(now / 130)), .alpha = i == over ? .78f : pulse});
  }
  // Pegadas até onde a joaninha iria se fosse solta nesta casa, pare ela no meio ou não.
  if (holding >= 0 && entry(over)) { Route r = Logic::route(lv, m->tiles, over, m->bugs[holding]); if (r.ok) board.trace(r.path, .9f); }

  Gfx::draw(Gfx::alive(A_TRAY), TRAY.x + 3, TRAY.y);
  Gfx::draw(Gfx::alive(A_COIN_MENU), 297, 28);
  if (!tutor.on) {
    Gfx::draw(Gfx::alive(A_COIN_BACK), 297, 82);
    if (!m->day && !save.dayMark(today()).stars) Gfx::draw(A_DOT, 312, 64);
    if (m->nqueue) {
      float t = during(queuePop, 260), s = t < 0 ? 1 : 1 + .3f * std::sin(t * 3.14f);
      Gfx::draw(A_BADGE, QUEUE.x, QUEUE.y - 30, {.scale = s}); Gfx::text(Gfx::TEXT, fmt("%d", m->nqueue), QUEUE.x, QUEUE.y - 39);
      Gfx::draw(Gfx::alive(A_NEXT), QUEUE.x, QUEUE.y);
    }
  }
  for (int i = 0; i < count(); i++) if (i != holding || drag.kind != drag.BUG) drawBeetle(bugs[i], bugSize());
  drawBeetle(gone, bugSize());
  if (drag.kind == drag.LEAF) board.drawLeaf(drag.at, 0, true);
  if (cursor >= 0) { Vec c = board.center(cursor); Gfx::draw(tutor.on ? A_CURSOR_L : A_CURSOR, c.x, c.y); }
  if (drag.kind == drag.BUG) drawBeetle(bugs[drag.bug], bugSize());
  for (auto& s : sparks) if (float t = during(s.at, 360); t >= 0) Gfx::draw(A_SPARKLE, s.p.x, s.p.y, {.scale = .4f + t, .angle = t, .alpha = 1 - t});
  if (mark.from >= 0) { float t = (now - mark.from) / 220, s = t > 1 ? 1 : t < .6f ? t * 1.95f : 1.17f - (t - .6f) * .42f; Gfx::draw(mark.win ? A_CHECK : A_FAIL, std::min(280.f, mark.at.x + 20), std::max(30.f, mark.at.y - 16), {.scale = s}); }
  Bits::draw(Bits::BOTTOM);
  if (hand.fade > .02f) {
    Vec p = hand.pos.at();
    if (hand.ghost >= 0) { Beetle g = bugs[hand.ghost]; g.held = false; g.fade = .75f; g.pos.jump(p); drawBeetle(g, bugSize()); }
    Gfx::draw(hand.grip ? A_HAND_CLOSED : A_HAND_OPEN, p.x + 12, p.y + 16, {.alpha = hand.fade});
  }
}

void drawTop(bool plates) {
  Garden::draw();
  if (!plates) return;
  if (tutor.on) {
    const Lesson& s = step(); Gfx::draw(Gfx::alive(A_COACH), 200, 56);
    Gfx::text(Gfx::SMALL, fmt(T(T_step), tutor.n + 1, 4), 200, 9);
    float h = Gfx::wrapped(Gfx::TEXT, tr(s.text), 0, 0, 340, Gfx::CENTER, 0, false);
    Gfx::wrapped(Gfx::TEXT, tr(s.text), 200, 28, 340); Gfx::wrapped(Gfx::SMALL, tr(s.tip), 200, 31 + h, 350, Gfx::CENTER, C2D_Color32(0x8a, 0x5a, 0x33, 255));
    if (now < toastUntil) { Gfx::draw(A_CHIP_290, 200, 224); Gfx::text(Gfx::SMALL, toastText, 200, 216, Gfx::CENTER, Gfx::WHITE, 274); }
    Bits::draw(Bits::TOP); return;
  }
  Gfx::draw(Gfx::alive(A_PLATE), 68, 25); Gfx::text(Gfx::TEXT, number(), 68, 6, Gfx::CENTER, Gfx::INK, 112); Gfx::text(Gfx::SMALL, title(), 68, 23, Gfx::CENTER, Gfx::INK, 112);
  int stars = Logic::stars(m->moves, count()); float t = during(movesPop, 260), s = t < 0 ? 1 : 1 + .2f * std::sin(t * 3.14f);
  Gfx::draw(Gfx::alive(A_PLATE), 332, 25); for (int k = 1; k <= 3; k++) Gfx::draw(Gfx::alive(stars == 4 ? A_STAR_CYAN : k > stars ? A_STAR_EMPTY : A_STAR), 332 + (k - 2) * 21, 17, {.scale = s * .9f});
  std::string moves = lv.limit ? fmt(T(T_daily_count), (int)m->moves, lv.limit) : m->moves == 1 ? T(T_moves_1) : fmt(T(T_moves_n), (int)m->moves);
  Gfx::text(Gfx::SMALL, moves, 332, 26, Gfx::CENTER, Gfx::INK, 116);
  for (int k = 0; k < lv.hearts; k++) {
    float a = during(heartLost, 600), z = k == m->hearts && a >= 0 ? 1 + .5f * std::sin(a * 6.28f) * (1 - a) : 1;
    Gfx::draw(Gfx::alive(k < m->hearts ? A_HEART : A_HEART_EMPTY), 200 + (k - (lv.hearts - 1) / 2.f) * 30, 18, {.scale = z});
  }
  int left = 0; for (int i = 0; i < count(); i++) left += !m->done[i];
  if (left) { Gfx::draw(A_CHIP_100, 200, 45); Gfx::text(Gfx::SMALL, left == 1 ? T(T_left_1) : fmt(T(T_left_n), left), 200, 37, Gfx::CENTER, Gfx::WHITE, 86); }
  std::string note = now < toastUntil ? toastText : m->day ? tr(DAILY_TEXT[Daily::kindOf(m->day)].rule) : "";
  if (note.size()) { bool wide = Gfx::width(Gfx::SMALL, note) > 154; Gfx::draw(wide ? A_CHIP_290 : A_CHIP_170, 200, 224); Gfx::text(Gfx::SMALL, note, 200, 216, Gfx::CENTER, Gfx::WHITE, wide ? 274 : 156); }
  Bits::draw(Bits::TOP);
}
}  // namespace Play
