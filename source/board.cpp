#include "board.h"

int Board::cellAt(Vec p, float slack) const {
  int a = std::floor((p.x - x) / pitch), b = std::floor((p.y - y) / pitch);
  if (a < 0 || a >= level->cols || b < 0) return -1;
  if (b >= level->rows) return p.y < y + level->rows * pitch + slack ? (level->rows - 1) * level->cols + a : -1;
  return b * level->cols + a;
}
void Board::place(int i, const Tile& t, double born) { leaf[i] = Leaf(); leaf[i].t = t; leaf[i].born = born; leaf[i].pos.jump(center(i)); }

void Board::drawLeaf(int i, float dx, bool big) {
  Leaf& l = leaf[i];
  if (l.t.o == HOLE) return;
  int id = l.t.c * 4 + l.t.s, art; float scale = 1;
  if (size == LeafSize::GAME) art = l.t.o == BLOCK ? (big ? A_BLOCK_IMG_M : A_BLOCK_IMG) : l.t.o == DEW ? (big ? A_DEW_IMG_M : A_DEW_IMG) : (big ? A_LEAF_M : A_LEAF) + id;
  else if (size == LeafSize::DEMO) { art = l.t.o == BLOCK ? A_BLOCK_IMG_M : l.t.o == DEW ? A_DEW_IMG_M : A_LEAF_M + id; if (big) scale = 1.14f; }
  else { art = A_LEAF_L + id; if (big) scale = 1.14f; }
  Gfx::Look k; k.scale = scale;
  if (l.born >= 0) {
    float t = (now - l.born) / 320; if (t < 0) return;
    if (t < 1) { float s = t < .7f ? t / .7f * 1.12f : 1.12f - (t - .7f) * .4f; k.scale *= s; k.angle -= (1 - t); }
  }
  if (l.gone >= 0) { float t = (now - l.gone) / 260; if (t >= 1) return; if (t > 0) { k.scale *= 1 + t * .25f; k.alpha = 1 - t; } }
  if (l.melt >= 0) { float t = (now - l.melt) / 300; if (t >= 1) return; k.scale *= 1 - t * .7f; k.alpha = 1 - t; }
  if (float t = during(l.squash, 240); t >= 0) { float a = t < .33f ? t * 3 : t < .7f ? 1 - (t - .33f) * 4 : -.48f + (t - .7f) * 1.6f; k.sx = 1 + .13f * a; k.sy = 1 - .17f * a; }
  if (float t = during(l.turn, 200); t >= 0) { float a = std::sin(t * 3.14f); k.angle += l.side * .25f * a; k.scale *= 1 - .1f * a; }
  if (float t = during(l.sway, 900); t >= 0) k.angle += std::sin(t * 12.57f) * .05f * (1 - t);
  k.angle += l.tilt * .01745f;
  l.shade += ((l.dim ? .62f : 0) - l.shade) * .15f; if (l.shade > .01f) k.dark = l.shade;
  Vec p = l.pos.at(); p.x += dx + shaking(l.shake);
  if (big) { Gfx::Look s = k; s.shadow = true; s.dark = 0; Gfx::draw(art, p.x, p.y + 4, s); }
  Gfx::draw(art, p.x, p.y, k);
}
void Board::draw(float dx, int skip) {
  int cell = size == LeafSize::TUTORIAL ? A_CELL_L : A_CELL;
  if (size != LeafSize::DEMO) for (int i = 0; i < level->size(); i++) if (walked[i] >= 0) { Vec c = center(i); Gfx::draw(cell, c.x + dx, c.y, {.scale = pitch / (size == LeafSize::TUTORIAL ? 60 : 36), .alpha = (float)std::min(.45, (now - walked[i]) / 300)}); }
  for (int i = 0; i < level->size(); i++) if (i != skip && !leaf[i].lifted) drawLeaf(i, dx);
  for (int i = 0; i < level->size(); i++) if (i != skip && leaf[i].lifted) drawLeaf(i, dx, true);
}
void Board::trace(const std::vector<int>& path, float alpha) {
  float gap = 12.7f, left = 0;
  for (size_t k = 0; k < path.size(); k++) {
    Vec b = center(path[k]); if (!k) { Gfx::draw(A_STEP, b.x, b.y, {.alpha = alpha}); left = gap; continue; }
    Vec a = center(path[k - 1]);
    for (; left <= pitch; left += gap) { float t = left / pitch; Gfx::draw(A_STEP, a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, {.alpha = alpha}); }
    left -= pitch;
  }
}

void updateBeetle(Beetle& b) {
  b.face += (b.faceTo - b.face) * .3f; if (std::abs(b.faceTo - b.face) < 1) b.face = b.faceTo;
  b.fade += (b.fadeTo - b.fade) * .18f; if (std::abs(b.fadeTo - b.fade) < .02f) b.fade = b.fadeTo;
}
void drawBeetle(const Beetle& b, BugSize size, float dx) {
  if (!b.here) return;
  bool big = size == BugSize::TUTORIAL, moving = b.walking || b.held || during(b.yay, 850) >= 0;
  int legs = moving ? 1 + (int)(now / 90) % 2 : 0, art = A_BUG + (b.bug.c * 4 + b.bug.s) * 3 + legs;
  if (big) art = A_BUG_L + (b.bug.c == RED ? 0 : b.bug.c == PURPLE ? 3 : 6) + legs;
  Vec p = b.pos.at(); p.x += dx + shaking(b.no);
  Gfx::Look k; k.alpha = b.fade; k.angle = b.face * .01745f;
  if (float t = during(b.yay, 850); t >= 0) { float j = std::abs(std::sin(t * 9.42f)) * (1 - t * .3f); p.y -= j * 14; k.angle += std::sin(t * 9.42f) * .22f; k.sx = 1.08f - j * .1f; k.sy = .92f + j * .1f; }
  else if (b.held) { k.angle -= .21f; k.scale = 1.08f; }
  else if (!b.walking) { float t = std::fmod(now / 1000 + b.idle, 6.); if (t < .9f) k.angle += std::sin(t * 13.96f) * .09f * (1 - t); }  // de vez em quando se remexe
  if (float t = during(b.hop, 260); t >= 0) k.scale *= 1 + .12f * std::sin(t * 3.14f);
  if (b.held) { Gfx::Look s = k; s.shadow = true; Gfx::draw(art, p.x + 2, p.y + 6, s); }
  if (b.held || b.selected) Gfx::draw(big ? A_GLOW_L : A_GLOW, p.x, p.y, k);
  Gfx::draw(art, p.x, p.y, k);
}
float heading(const Level& l, int from, int to, float before) {
  int d = to - from;
  return d == -l.cols ? 0 : d == 1 ? 90 : d == -1 ? -90 : before > 0 ? 180 : -180;
}
