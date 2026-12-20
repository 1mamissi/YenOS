// Only UI strings are localized. User text, package names and shell syntax
// retain their spelling. High bytes are private glyph indices, not UTF-8.
#include "han.h"
static const char *localized(const char *p) {
  if (english || (B)*p >= 128 || *p < '<')
    return p;
  for (U i = 0; i < sizeof(labels) / sizeof(labels[0]); i++)
    if (*p == labels[i][0][0] && eq(p, labels[i][0]))
      return labels[i][1];
  return p;
}
static int widthOf(B ch, int s) {
  return ch < 128 ? 6 * s : (s >= 4 ? 39 : (s == 3 ? 29 : 26));
}
static void symbol(int x, int y, B ch, int s, int c) {
  if (ch < 128) {
    letter(x, y, ch, s, c);
    return;
  }
  int id = ch - 128;
  if (id >= (int)(sizeof(han) / sizeof(han[0])))
    return;
  int kind = s >= 4 ? 2 : s == 3 ? 1 : 0;
  int side = kind == 2 ? 36 : kind == 1 && nativeType ? 27 : 24;
  int top = y + (7 * s - side) / 2;
  if (x < 0 || top < 0 || x + side > W || top + side > HEIGHT)
    return;
  if (nativeType) {
    outl(0x5e4, (U)x | ((U)top << 9) | ((U)id << 19) | ((U)(c & 15) << 26) |
                    ((U)kind << 30));
    return;
  }
  int scale = side / 12;
  for (int j = 0; j < 12; j++)
    for (int i = 0; i < 12; i++)
      if (han[id][j] & (1 << i))
        rect(x + i * scale, top + j * scale, scale, scale, c);
}
static void phrase(int x, int y, const char *p, int s, int c) {
  while (*p) {
    B ch = *p++;
    symbol(x, y, ch, s, c);
    x += widthOf(ch, s);
  }
}
static void text(int x, int y, const char *p, int s, int c) {
  phrase(x, y, localized(p), s, c);
}
static void mid(int x, int y, const char *p, int s, int c) {
  p = localized(p);
  int width = 0;
  for (const char *q = p; *q; q++)
    width += widthOf(*q, s);
  phrase(x - (width - s) / 2, y, p, s, c);
}
