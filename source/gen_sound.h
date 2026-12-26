// Gerado a partir da versão web do jogo. A ordem segue a de romfs/sound/sfx.bin.
#pragma once

constexpr int MUSIC_LOOP = 4576919, MUSIC_END = 9152238;  // em amostras
enum Clip : int {
  S_TOQUE = 0,
  S_ABRIR = 1,
  S_FECHAR = 2,
  S_PEGAR = 3,
  S_TROCAR = 4,
  S_SOLTAR = 10,
  S_BLOCO = 11,
  S_OI = 12,
  S_VOLTA = 18,
  S_RECUSA = 24,
  S_PASSO = 30,
  S_SILABA = 43,
  S_ORVALHO = 121,
  S_CHEGOU = 122,
  S_FOLHA = 128,
  S_NASCER = 137,
  S_PAROU = 140,
  S_FILA = 146,
  S_DICA = 147,
  S_ESTRELA = 148,
  S_VENCEU = 154,
  S_PERDEU = 155,
  CLIP_COUNT = 156
};
