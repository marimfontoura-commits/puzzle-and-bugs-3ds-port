#pragma once
#include "gen_sound.h"

namespace Audio {
  void init();
  void exit();
  extern bool ready;          // falso quando o aparelho não tem o dspfirm.cdc
  void setMusic(bool on);
  extern bool effects;
  void play(int clip, float volume = 1, float delay = 0);  // delay em milissegundos
  void duck(float ms = 1000);  // a música abaixa nos momentos de festa ou de tropeço
  void update();
}
