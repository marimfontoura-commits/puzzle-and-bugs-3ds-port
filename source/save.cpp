#include "save.h"
#include <3ds.h>
#include <sys/stat.h>
#include <cstdio>
#include "co.h"

Save save;
namespace {
const char *DIR = "sdmc:/3ds/puzzle-and-bugs", *FILE_ = "sdmc:/3ds/puzzle-and-bugs/save.dat", *NEXT = "sdmc:/3ds/puzzle-and-bugs/save.new";
double changed = -1;

bool sane(const Match& m) {
  if (m.nbugs < 0 || m.nbugs > MAX_BUGS || m.nqueue < 0 || m.nqueue > MAX_BUGS || m.lv < -1 || m.lv > MAX_LEVEL) return false;
  for (auto& t : m.tiles) if (t.c < 0 || t.c >= COLORS || t.s < 0 || t.s >= SHAPES || t.o < 0 || t.o > DEW) return false;
  for (auto& b : m.bugs) if (b.c < 0 || b.c >= COLORS || b.s < 0 || b.s >= SHAPES) return false;
  for (int s : m.slots) if (s < -1 || s >= MAX_BUGS) return false;
  for (int q : m.queue) if (q < 0 || q >= MAX_BUGS) return false;
  return true;
}
bool read(const char* path) {
  FILE* f = fopen(path, "rb"); if (!f) return false;
  static Save s; s = Save();
  bool ok = fread(&s, sizeof s, 1, f) == 1 && !__builtin_memcmp(s.magic, "PB3D", 4) && s.version == 1;
  fclose(f);
  if (!ok || s.lang < -1 || s.lang > 2 || s.last < 0 || s.last > MAX_LEVEL || s.freed < 0) return false;
  for (auto& b : s.garden) if (b.c < 0 || b.c >= COLORS || b.s < 0 || b.s >= SHAPES) return false;
  if (!sane(s.game)) s.game = Match();
  if (!sane(s.daily)) s.daily = Match();
  save = s; return true;
}
}  // namespace

void loadSave() { if (!read(FILE_)) read(NEXT); }
void keep() { changed = now; }
void flushSave(bool force, bool idle) {
  if (changed < 0 || (!force && (!idle || now - changed < 700))) return;
  changed = -1;
  mkdir("sdmc:/3ds", 0777); mkdir(DIR, 0777);
  FILE* f = fopen(NEXT, "wb"); if (!f) return;
  bool ok = fwrite(&save, sizeof save, 1, f) == 1; ok = !fclose(f) && ok;
  if (ok) { remove(FILE_); rename(NEXT, FILE_); }  // se faltar bateria no meio, uma das duas cópias sobra inteira
}
int today() { return (int)((osGetTime() / 86400000ULL) - 25567); }  // osGetTime conta desde 1900, na hora local
