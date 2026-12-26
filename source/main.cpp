// Puzzle and Bugs para Nintendo 3DS. Um jogo feito por Myriall (Mari Fontoura).
#include <3ds.h>
#include <algorithm>
#include <cstdlib>
#include "audio.h"
#include "garden.h"
#include "gfx.h"
#include "play.h"
#include "ui.h"

double now = 0;
Input in;

// ---------- roteiros ----------
static std::vector<Wait*> waiting;
void Wait::await_suspend(std::coroutine_handle<> me) { h = me; waiting.push_back(this); }
Wait::~Wait() { std::erase(waiting, this); }
void runScripts() {
  for (int guard = 0; guard < 64; guard++) {  // um roteiro pode apagar outros, então a lista é relida a cada vez
    auto next = std::find_if(waiting.begin(), waiting.end(), [](Wait* w) { return w->until <= now; });
    if (next == waiting.end()) return;
    auto h = (*next)->h; waiting.erase(next); h.resume();
  }
}

static void readInput() {
  hidScanInput(); touchPosition t; bool was = in.touching;
  in.down = hidKeysDown(); in.held = hidKeysHeld(); in.repeat = hidKeysDownRepeat(); in.touching = in.held & KEY_TOUCH;
  in.pressed = in.touching && !was; in.released = !in.touching && was;
  if (in.touching) {
    hidTouchRead(&t); in.pen = {(float)t.px, (float)t.py};
    if (in.pressed) { in.from = in.pen; in.dragged = false; }
    if (std::hypot(in.pen.x - in.from.x, in.pen.y - in.from.y) > 6) in.dragged = true;
  }
}
static int systemLanguage() {
  u8 code = CFG_LANGUAGE_EN; if (R_SUCCEEDED(cfguInit())) { CFGU_GetSystemLanguage(&code); cfguExit(); }
  return code == CFG_LANGUAGE_PT ? 0 : code == CFG_LANGUAGE_ES ? 2 : 1;
}

int main() {
  osSetSpeedupEnable(true);
  gfxInitDefault(); gfxSet3D(true); romfsInit();
  C3D_Init(C3D_DEFAULT_CMDBUF_SIZE * 2);
  if (!Gfx::init()) { consoleInit(GFX_BOTTOM, nullptr); printf("Puzzle and Bugs: faltou um arquivo ou memoria."); while (aptMainLoop()) { hidScanInput(); if (hidKeysDown()) break; gspWaitForVBlank(); } gfxExit(); return 1; }
  C3D_RenderTarget *left = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT), *right = C2D_CreateScreenTarget(GFX_TOP, GFX_RIGHT), *bottom = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
  srand(svcGetSystemTick()); Logic::seed(svcGetSystemTick()); hidSetRepeatParameters(20, 7);

  loadSave(); lang = save.lang >= 0 ? save.lang : systemLanguage();
  Gfx::wiggle = save.wiggle; Audio::effects = save.effects; Audio::setMusic(save.music); Audio::init(); Audio::setMusic(save.music);
  Garden::init(); if (save.taught) Play::load(false);
  Ui::open(Ui::HOME);

  const double start = svcGetSystemTick() / CPU_TICKS_PER_MSEC; constexpr u32 GRASS = C2D_Color32(0xa8, 0xcf, 0x86, 255);
  double clock = 0;
  while (aptMainLoop()) {
    double t = svcGetSystemTick() / CPU_TICKS_PER_MSEC - start;
    now += std::min(50., t - clock); clock = t;  // depois de uma pausa do sistema, o jogo continua de onde estava
    readInput();
    if ((in.down & KEY_SELECT) && Ui::screen() == Ui::HOME) break;
    Gfx::frame = Gfx::wiggle ? (int)(now / 240) % 3 : 0;
    runScripts(); Ui::update(); Play::update(Ui::screen() == Ui::PLAY); Garden::update(); Audio::update();
    flushSave(false, !in.touching);

    float depth = osGet3DSliderState();
    C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
    C2D_TargetClear(bottom, GRASS); C2D_SceneBegin(bottom); Gfx::eye = 0; Ui::drawBottom();
    C2D_TargetClear(left, GRASS); C2D_SceneBegin(left); Gfx::eye = -depth; Ui::drawTop();
    if (depth > 0) { C2D_TargetClear(right, GRASS); C2D_SceneBegin(right); Gfx::eye = depth; Ui::drawTop(); }
    C3D_FrameEnd(0);
  }
  flushSave(true);
  Audio::exit(); Gfx::exit(); C3D_Fini(); romfsExit(); gfxExit();
  return 0;
}
