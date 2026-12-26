#include "audio.h"
#include <3ds.h>
#include <tremor/ivorbisfile.h>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <vector>
#include "co.h"

namespace Audio {
bool ready = false, effects = true;
namespace {
constexpr int MUSIC = 0, FIRST = 1, VOICES = 18, RATE = 32000, BLOCK = 8192, BLOCKS = 4;  // cada bloco dura 256 ms

// ---------- música: um fio à parte decodifica o arquivo ----------
OggVorbis_File song; ndspWaveBuf blocks[BLOCKS]; s16* pcm = nullptr;
Thread worker = nullptr; LightEvent wake; volatile bool quit = false;
bool musicOn = true, hasSong = false; float volume = 1; double duckUntil = 0;

void fill(ndspWaveBuf& b) {
  char* out = (char*)b.data_vaddr; int want = BLOCK * 4, got = 0;
  while (got < want && !quit) {
    long left = MUSIC_END - (long)ov_pcm_tell(&song), n = 0;
    if (left > 0) n = ov_read(&song, out + got, std::min<long>(want - got, left * 4), nullptr);
    if (n <= 0) { if (ov_pcm_seek(&song, MUSIC_LOOP)) break; continue; }
    got += n;
  }
  if (got < want) memset(out + got, 0, want - got);
  DSP_FlushDataCache(out, want); ndspChnWaveBufAdd(MUSIC, &b);
}
void work(void*) {
  while (!quit) {
    for (auto& b : blocks) if (!quit && (b.status == NDSP_WBUF_DONE || b.status == NDSP_WBUF_FREE)) fill(b);
    LightEvent_Wait(&wake);
  }
}
void mix(int channel, float v, float pan = 0) { float m[12] = {}; m[0] = v * (1 - std::max(0.f, pan)); m[1] = v * (1 + std::min(0.f, pan)); ndspChnSetMix(channel, m); }

// ---------- efeitos ----------
struct Sample { u32 at, size; };
std::vector<Sample> table; s16* bank = nullptr; ndspWaveBuf voice[VOICES]; int turn = 0;
struct Later { int clip; float volume; double at; };
std::vector<Later> later;

void start(int clip, float v) {
  if (clip < 0 || clip >= (int)table.size()) return;
  int k = turn;
  for (int i = 0; i < VOICES; i++) { int j = (turn + i) % VOICES; if (voice[j].status == NDSP_WBUF_DONE || voice[j].status == NDSP_WBUF_FREE) { k = j; break; } }
  turn = (k + 1) % VOICES;
  int c = FIRST + k; ndspChnWaveBufClear(c); mix(c, v);
  voice[k] = {}; voice[k].data_vaddr = bank + table[clip].at; voice[k].nsamples = table[clip].size;
  ndspChnWaveBufAdd(c, &voice[k]);
}
}  // namespace

// O emulador imita o chip de som e não precisa do dspfirm.cdc; o console precisa do arquivo verdadeiro, no cartão.
bool emulator() { s64 yes = 0; return R_SUCCEEDED(svcGetSystemInfo(&yes, 0x20000, 0)) && yes; }

void init() {
  static const u8 pretend[0x300] = {};
  if (emulator()) ndspUseComponent(pretend, sizeof pretend, 0xFF, 0xFF);
  if (R_FAILED(ndspInit())) return;
  ndspSetOutputMode(NDSP_OUTPUT_STEREO);
  if (FILE* f = fopen("romfs:/sound/sfx.bin", "rb")) {
    u32 count = 0, total = 0; fread(&count, 4, 1, f); table.resize(count);
    for (auto& s : table) { fread(&s.size, 4, 1, f); s.at = total; total += s.size; }
    bank = (s16*)linearAlloc(total * 2);
    if (bank) { fread(bank, 2, total, f); DSP_FlushDataCache(bank, total * 2); } else table.clear();
    fclose(f);
  }
  for (int c = FIRST; c < FIRST + VOICES; c++) { ndspChnReset(c); ndspChnSetInterp(c, NDSP_INTERP_LINEAR); ndspChnSetRate(c, 22050); ndspChnSetFormat(c, NDSP_FORMAT_MONO_PCM16); }
  ready = true;
  FILE* f = fopen("romfs:/sound/music.ogg", "rb");
  if (!f) return;
  if (ov_open(f, &song, nullptr, 0)) { fclose(f); return; }
  hasSong = true;
  pcm = (s16*)linearAlloc(BLOCK * BLOCKS * 4);
  if (!pcm) return;
  ndspChnReset(MUSIC); ndspChnSetInterp(MUSIC, NDSP_INTERP_LINEAR); ndspChnSetRate(MUSIC, RATE); ndspChnSetFormat(MUSIC, NDSP_FORMAT_STEREO_PCM16);
  volume = musicOn; mix(MUSIC, volume); ndspChnSetPaused(MUSIC, !musicOn);
  for (int i = 0; i < BLOCKS; i++) { blocks[i] = {}; blocks[i].data_vaddr = pcm + i * BLOCK * 2; blocks[i].nsamples = BLOCK; }
  LightEvent_Init(&wake, RESET_ONESHOT);
  ndspSetCallback([](void*) { LightEvent_Signal(&wake); }, nullptr);
  s32 priority = 0x30; svcGetThreadPriority(&priority, CUR_THREAD_HANDLE);
  worker = threadCreate(work, nullptr, 32 * 1024, std::max<s32>(0x18, priority - 1), -2, false);
}
void exit() {
  if (!ready) return;
  quit = true;
  if (worker) { LightEvent_Signal(&wake); threadJoin(worker, U64_MAX); threadFree(worker); }
  ndspSetCallback(nullptr, nullptr); ndspExit();
  if (hasSong) ov_clear(&song);
  if (pcm) linearFree(pcm);
  if (bank) linearFree(bank);
}
void setMusic(bool on) { musicOn = on; if (ready && on) ndspChnSetPaused(MUSIC, false); }
void duck(float ms) { duckUntil = now + ms; }
void play(int clip, float v, float delay) {
  if (!ready || !effects) return;
  if (delay > 0) later.push_back({clip, v, now + delay}); else start(clip, v);
}
void update() {
  if (!ready) return;
  for (size_t i = 0; i < later.size();) if (now >= later[i].at) { if (effects) start(later[i].clip, later[i].volume); later.erase(later.begin() + i); } else i++;
  float goal = !musicOn ? 0 : now < duckUntil ? .4f : 1;
  if (volume == goal) return;
  volume += (goal - volume) * (goal < volume ? .25f : .06f); if (std::abs(volume - goal) < .01f) volume = goal;
  mix(MUSIC, volume); if (!volume && !musicOn) ndspChnSetPaused(MUSIC, true);
}
}  // namespace Audio
