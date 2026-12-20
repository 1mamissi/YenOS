// Optional mobile glyphs are rasterized by the host in memory once at boot.
// Four alpha levels per pixel. No font files or managed object references.
#include "codes.h"
enum { HAN_COUNT = sizeof(nativeChars) / sizeof(nativeChars[0]) };
static B shapes[HAN_COUNT][144];
static int typesReady;
U scalar(U index) { return index < HAN_COUNT ? nativeChars[index] : 0; }
B *tiles(void) { return &shapes[0][0]; }
void enableFont(void) { typesReady = 1; }
static void paintCharacter(U param) {
  U x = param & 511, y = (param >> 9) & 1023, id = (param >> 19) & 127,
    ink = (param >> 26) & 15, kind = param >> 30;
  U size = kind == 2 ? 36 : kind == 1 ? 27 : 24;
  if (id >= HAN_COUNT || !typesReady || x + size > 432 || y + size > 864)
    return;
  Pixel f = colors[ink];
  for (U j = 0; j < size; j++) {
    Pixel *row = pixels + (y + j) * 432 + x;
    const B *shape = shapes[id] + (j * 24 / size) * 6;
    for (U i = 0; i < size; i++) {
      U src = i * 24 / size;
      U a = (shape[src / 4] >> ((src % 4) * 2)) & 3;
      if (!a)
        continue;
      if (a == 3) {
        row[i] = f;
        continue;
      }
      U b = 3 - a, back = row[i];
#ifdef ANDROID
      U r = (((f >> 11) * a + (back >> 11) * b + 1) / 3) << 11;
      U g = ((((f >> 5) & 63) * a + ((back >> 5) & 63) * b + 1) / 3) << 5;
      U blue = ((f & 31) * a + (back & 31) * b + 1) / 3;
      row[i] = r | g | blue;
#else
      U value = 0xff000000;
      for (U shift = 0; shift < 24; shift += 8)
        value |=
            ((((f >> shift) & 255) * a + ((back >> shift) & 255) * b + 1) / 3)
            << shift;
      row[i] = value;
#endif
    }
  }
}
