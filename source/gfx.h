// Desenho nas duas telas: imagens, textos e pedacinhos animados.
#pragma once
#include <citro2d.h>
#include <string>
#include "gen_art.h"
#include "gen_data.h"

constexpr float TOP_W = 400, BOT_W = 320, H = 240;
struct Vec { float x = 0, y = 0; };

namespace Gfx {
  bool init();
  void exit();
  extern int frame;     // versão do contorno tremidinho: 0, 1 ou 2
  extern bool wiggle;
  extern float eye;     // deslocamento do 3D neste olho; 0 na tela de baixo

  struct Look { float scale = 1, angle = 0, alpha = 1, sx = 1, sy = 1, dark = 0; bool shadow = false; float depth = 0; };
  void draw(int art, float cx, float cy, const Look& = {});
  inline int alive(int art) { return art + frame; }  // para os desenhos com três versões
  void rect(float x, float y, float w, float h, u32 color);
  void line(Vec a, Vec b, float width, u32 color);
  void lawn(float scroll = 0, float depth = 0);

  enum Font { SMALL, TEXT, BIG, FONTS };
  enum Align { LEFT, CENTER };
  constexpr u32 INK = C2D_Color32(0x35, 0x24, 0x25, 255), WHITE = C2D_Color32(255, 255, 255, 255);
  float width(Font, const std::string&);
  int lineHeight(Font);
  // Encolhe o texto se ele passar de "max".
  void text(Font, const std::string&, float x, float y, Align = CENTER, u32 color = INK, float max = 1000, float depth = 0);
  void outlined(Font, const std::string&, float x, float y);
  // Quebra o texto na largura dada. Devolve a altura; draw = false só mede.
  float wrapped(Font, const std::string&, float x, float y, float w, Align = CENTER, u32 color = INK, bool draw = true, float depth = 0);
}

namespace Bits {  // pétalas, corações, notas e gotas
  enum Where { BOTTOM, TOP };
  enum What { PETAL, HEART, NOTE, DROP };
  void burst(Where, Vec, std::initializer_list<What>, int count, float reach = 45, float lift = 22);
  void rain(Where, int count);
  void draw(Where);
  void clear();
}

extern int lang;
inline const char* tr(const Text3& t) { return t.in[lang]; }
inline const char* T(TextId id) { return TEXTS[id].in[lang]; }
std::string fmt(const char* f, ...);
float rnd(float a, float b);
