#include "gfx.h"
#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdlib>
#include <vector>
#include "co.h"

int lang = 0;
float rnd(float a, float b) { return a + (b - a) * (rand() / (float)RAND_MAX); }
std::string fmt(const char* f, ...) {
  char out[256]; va_list a; va_start(a, f); vsnprintf(out, sizeof out, f, a); va_end(a);
  return out;
}

namespace Gfx {
int frame = 0; bool wiggle = true; float eye = 0;
namespace {
constexpr int SHEETS = sizeof ATLAS / sizeof *ATLAS;
C2D_SpriteSheet sheets[SHEETS];
C2D_Image images[ART_COUNT];
C2D_Font fonts[FONTS];
float unit[FONTS], ascent[FONTS]; int high[FONTS];
C2D_TextBuf buffer;

// Uma linha já medida pelo citro2d.
C2D_Text parse(Font f, const std::string& s) {
  C2D_Text t;
  if (C2D_TextBufGetNumGlyphs(buffer) + s.size() > 3500) C2D_TextBufClear(buffer);
  C2D_TextFontParse(&t, fonts[f], buffer, s.c_str());
  return t;
}
}  // namespace

bool init() {
  if (!C2D_Init(C2D_DEFAULT_MAX_OBJECTS)) return false;
  C2D_Prepare();
  int n = 0;
  for (int k = 0; k < SHEETS; k++) {
    sheets[k] = C2D_SpriteSheetLoad(fmt("romfs:/gfx/%s.t3x", ATLAS[k]).c_str());
    if (!sheets[k]) return false;
    for (int first = n; n < ATLAS_END[k]; n++) images[n] = C2D_SpriteSheetGetImage(sheets[k], n - first);
    C3D_TexSetFilter(images[n - 1].tex, GPU_LINEAR, GPU_LINEAR);
  }
  const char* names[FONTS] = {"small", "text", "big"};
  for (int k = 0; k < FONTS; k++) {
    fonts[k] = C2D_FontLoad(fmt("romfs:/fonts/%s.bcfnt", names[k]).c_str());
    if (!fonts[k]) return false;
    auto* info = C2D_FontGetInfo(fonts[k]);
    unit[k] = info->tglp->cellHeight / 30.f; high[k] = info->lineFeed; ascent[k] = info->tglp->baselinePos;
  }
  buffer = C2D_TextBufNew(4096);
  return buffer;
}
void exit() {
  C2D_TextBufDelete(buffer);
  for (auto f : fonts) if (f) C2D_FontFree(f);
  for (auto s : sheets) if (s) C2D_SpriteSheetFree(s);
  C2D_Fini();
}

void draw(int art, float cx, float cy, const Look& k) {
  const C2D_Image& img = images[art];
  float w = img.subtex->width, h = img.subtex->height, x = cx + eye * k.depth;
  if (k.alpha <= 0) return;
  // Parado e no tamanho certo, encaixa nos pontos da tela para ficar nítido.
  if (k.scale == 1 && k.sx == 1 && k.sy == 1 && !k.angle) { x = std::floor(x - w / 2 + .5f) + w / 2; cy = std::floor(cy - h / 2 + .5f) + h / 2; }
  w *= k.scale * k.sx; h *= k.scale * k.sy;
  C2D_DrawParams p = {{x, cy, w, h}, {w / 2, h / 2}, 0, k.angle};
  C2D_ImageTint tint;
  if (k.shadow) {
    C2D_PlainImageTint(&tint, C2D_Color32f(.1f, .05f, .05f, .3f * k.alpha), 1);
    C2D_DrawImage(img, &p, &tint);
  } else if (k.alpha < 1 || k.dark > 0) {
    C2D_PlainImageTint(&tint, C2D_Color32f(.08f, .05f, .03f, k.alpha), k.dark);
    C2D_DrawImage(img, &p, &tint);
  } else C2D_DrawImage(img, &p, nullptr);
}
void rect(float x, float y, float w, float h, u32 color) { C2D_DrawRectSolid(x, y, 0, w, h, color); }
void line(Vec a, Vec b, float width, u32 color) { C2D_DrawLine(a.x, a.y, color, b.x, b.y, color, width, 0); C2D_DrawCircleSolid(b.x, b.y, 0, width / 2, color); }
void lawn(float scroll, float depth) {
  float y = std::fmod(scroll, H); if (y < 0) y += H;
  for (float at = y - H; at < H; at += H) draw(alive(A_LAWN), eye || depth ? 200 : 160, at + H / 2, {.depth = depth});
}

float width(Font f, const std::string& s) { C2D_Text t = parse(f, s); float w = 0; C2D_TextGetDimensions(&t, unit[f], unit[f], &w, nullptr); return w; }
int lineHeight(Font f) { return high[f]; }
void text(Font f, const std::string& s, float x, float y, Align align, u32 color, float max, float depth) {
  C2D_Text t = parse(f, s); float w = 0, k = unit[f];
  C2D_TextGetDimensions(&t, k, k, &w, nullptr);
  if (w > max) { y += high[f] * (1 - max / w) * .6f; k *= max / w; w = max; }
  x += eye * depth;
  C2D_DrawText(&t, C2D_WithColor, std::floor(align == CENTER ? x - w / 2 + .5f : x), std::floor(y + .5f), 0, k, k, color);
}
void outlined(Font f, const std::string& s, float x, float y) {
  for (int k = 0; k < 8; k++) text(f, s, x + std::lround(2 * std::cos(k * .785f)), y + std::lround(2 * std::sin(k * .785f)), CENTER, INK);
  text(f, s, x, y, CENTER, WHITE);
}
float wrapped(Font f, const std::string& s, float x, float y, float w, Align align, u32 color, bool show, float depth) {
  std::vector<std::string> lines; std::string line, word;
  for (size_t i = 0; i <= s.size(); i++) {
    if (i < s.size() && s[i] != ' ' && s[i] != '\n') { word += s[i]; continue; }
    std::string more = line.empty() ? word : line + " " + word;
    if (!line.empty() && width(f, more) > w) { lines.push_back(line); line = word; } else line = more;
    word.clear();
    if (i < s.size() && s[i] == '\n') { lines.push_back(line); line.clear(); }
  }
  lines.push_back(line);
  if (show) for (size_t k = 0; k < lines.size(); k++) text(f, lines[k], x, y + k * high[f], align, color, 1000, depth);
  return lines.size() * high[f];
}
}  // namespace Gfx

namespace Bits {
namespace {
struct Bit { Where where; int art; float x, y, vx, vy, spin, fall; double from; float life; };
std::vector<Bit> bits;
}
void clear() { bits.clear(); }
void burst(Where where, Vec p, std::initializer_list<What> kinds, int count, float reach, float lift) {
  for (int k = 0; k < count && bits.size() < 90; k++) {
    float a = (k + rnd(0, 1)) / count * 6.28f, far = rnd(.5f, 1) * reach, life = rnd(700, 1100);
    What what = kinds.begin()[k % kinds.size()];
    int art = what == PETAL ? A_PETAL + k % 3 : what == HEART ? A_BIT_HEART : what == NOTE ? A_BIT_NOTE : A_BIT_DROP;
    bits.push_back({where, art, p.x, p.y, std::cos(a) * far, std::sin(a) * far * .8f - lift, rnd(-4, 4), lift + 25, now, life});
  }
}
void rain(Where where, int count) {
  for (int k = 0; k < count && bits.size() < 90; k++)
    bits.push_back({where, A_PETAL + k % 4, rnd(0, where == TOP ? TOP_W : BOT_W), -12, rnd(-30, 30), 260, rnd(-8, 8), 0, now + rnd(0, 1500), rnd(2400, 4200)});
}
void draw(Where where) {
  std::erase_if(bits, [](const Bit& b) { return now > b.from + b.life; });
  for (const Bit& b : bits) {
    if (b.where != where || now < b.from) continue;
    float t = (now - b.from) / b.life; bool rain = !b.fall;
    float go = rain ? t : 1 - (1 - t) * (1 - t);
    Gfx::draw(b.art, b.x + b.vx * go, b.y + b.vy * go + b.fall * t * t * 2, {.scale = rain ? 1 : t < .15f ? .3f + t * 5 : 1.05f - t * .4f, .angle = b.spin * t, .alpha = rain ? 1 : std::min(1.f, (1 - t) * 2), .depth = -2});
  }
}
}  // namespace Bits
