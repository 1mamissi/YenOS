#include "font.h"
enum {
  INK,
  BG,
  CARD,
  EDGE,
  MUTED,
  WHITE,
  MINT,
  PEACH,
  BLUE,
  PINK,
  LILAC,
  SUN,
  GOLD,
  DEEP,
  DIM,
  ICE
};
static const U colors[] = {0x0c0e20, 0x11152c, 0x202541, 0x363b5b,
                           0xa8b1d2, 0xfff9ef, 0x7ff4d4, 0xffba86,
                           0x87c2ff, 0xff8ca3, 0xbfacff, 0xfff1cb,
                           0xffcf78, 0x171b35, 0x687499, 0xbce4ff};
static U mix(U a, U b, int t) {
  U c = 0;
  for (int i = 0; i < 24; i += 8)
    c |= ((((a >> i) & 255) * (256 - t) + ((b >> i) & 255) * t) >> 8) << i;
  return c;
}
static void pal(int idx, U rgb) {
  out(0x3c8, idx);
  out(0x3c9, rgb >> 18);
  out(0x3c9, (rgb >> 10) & 63);
  out(0x3c9, (rgb >> 2) & 63);
}
static void palette(void) {
  for (int i = 0; i < 16; i++)
    pal(i, colors[i]);
  U top = theme ? 0x112542 : 0x211c49, mid = theme ? 0x337794 : 0x744986,
    band = theme ? 0x72d7cd : 0xe98498, light = theme ? 0xffedbd : 0xffc685;
  for (int i = 0; i < 48; i++) {
    pal(16 + i, mix(top, mid, i * 256 / 48));
    pal(64 + i, mix(mid, band, i * 256 / 48));
    pal(112 + i, mix(band, light, i * 256 / 48));
    pal(160 + i, mix(theme ? 0x549dbe : 0xb56b9b, colors[BG], i * 256 / 47));
  }
  U ridges[5] = {0xb16889, 0x815580, 0x533f72, 0x302954, 0x171a34};
  for (int i = 0; i < 5; i++)
    pal(208 + i, theme ? mix(ridges[i], 0x004662, 148) : ridges[i]);
  pal(213, theme ? 0x9fdbcc : 0xfba89a);
  pal(214, theme ? 0xc6ece1 : 0xffd1a1);
  pal(215, theme ? 0x83cacc : 0xf5b4c8);
}
static void rect(int x, int y, int w, int h, int c) {
  int end = min(W, x + w), bottom = min(HEIGHT, y + h);
  x = max(x, 0);
  y = max(y, 0);
  if (end <= x || bottom <= y)
    return;
  if (!x && end == W) {
    fill(fb + y * W, W * (bottom - y), c);
    return;
  }
  for (; y < bottom; y++)
    fill(fb + y * W + x, end - x, c);
}
static void box(int x, int y, int w, int h, int r, int c) {
  int z = 0;
  for (int i = 0; i < r; i++) {
    while ((z + 1) * (z + 1) + (r - i) * (r - i) <= r * r)
      z++;
    rect(x + r - z, y + i, w - 2 * r + 2 * z, 1, c);
    rect(x + r - z, y + h - 1 - i, w - 2 * r + 2 * z, 1, c);
  }
  rect(x, y + r, w, h - 2 * r, c);
}
static void dot(int x, int y, int r, int c) {
  box(x - r, y - r, r * 2 + 1, r * 2 + 1, r, c);
}
static void letter(int x, int y, char ch, int s, int col) {
  if (ch >= 'a' && ch <= 'z')
    ch -= 32;
  if ((B)ch > 127)
    return;
  for (int j = 0; j < 7; j++)
    for (int i = 0; i < 5; i++)
      if (glyph[(B)ch][j] & (16 >> i))
        rect(x + i * s, y + j * s, s, s, col);
}
#include "type.h"
static void button(int x, int y, int w, const char *s, int col) {
  box(x, y, w, 46, 12, col);
  mid(x + w / 2, y + 16, s, 2, col == CARD || col == EDGE ? WHITE : INK);
}
static U seed;
static int rnd(int n) {
  seed = seed * 1664525 + 1013904223;
  return (seed >> 9) % n;
}
static void tree(int x, int y, int h, int c) {
  rect(x - 1, y - h, 3, h, c);
  for (int j = 0; j < 3; j++) {
    int t = h * (3 + j) / 10;
    for (int k = 0; k < t; k++) {
      int a = k / 3;
      rect(x - a, y - h + j * h / 5 + k, 2 * a + 1, 1, c);
    }
  }
}
static void landscape(void) {
  seed = 67;
  for (int y = 0; y < 440; y++)
    rect(0, y, W, 1, 16 + min(143, y * y / 1190));
  for (int i = 0; i < 70; i++) {
    int x = rnd(W), y = 36 + rnd(254);
    int c = i % 4 == 0 ? WHITE : 215;
    rect(x, y, 2, 2, c);
    if (i % 12 == 0) {
      rect(x - 3, y, 8, 2, c);
      rect(x, y - 3, 2, 8, c);
    }
  }
  for (int i = 0; i < 12; i++)
    rect(319 - i * 3, 150 + i * 2, 4, 1, i < 6 ? WHITE : LILAC);
  dot(268, 352, 60, 213);
  dot(268, 352, 50, 214);
  dot(268, 352, 44, SUN);
  for (int i = 0; i < 17; i++) {
    int x = rnd(440) - 30, y = 326 + rnd(75), w = 13 + rnd(68);
    rect(x, y, w, 2, 214);
    rect(x + 5, y + 4, w / 2, 1, 213);
  }
  for (int k = 0; k < 4; k++) {
    int b = 0, a = 0;
    for (int x = 0; x < W; x++) {
      if (x % 36 == 0) {
        a = b ? b : 365 + 14 * k;
        b = 365 + k * 15 + rnd(42);
      }
      int y = a + (b - a) * (x % 36) / 36 + 25 - abs(x - 247) / 4 + rnd(3);
      rect(x, y, 1, 448 - y, 208 + k);
      if (k > 1 && x % 6 == 1)
        tree(x, y + 3, 4 + rnd(11), 208 + k);
    }
  }
  for (int y = 438; y < 563; y++) {
    int j = (y - 438) * 47 / 124;
    rect(0, y, W, 1, 160 + j);
    for (int k = 0; k < 5; k++)
      rect(rnd(W), y, 6 + rnd(25), 1, 160 + max(j - 5, 0));
    if (y < 482 && y % 3 != 0)
      rect(238 + rnd(27), y, 10 + rnd(40), 1, y < 450 ? 214 : 213);
  }
  for (int k = 0; k < 2; k++)
    for (int i = 0; i < 156; i++) {
      int x = k ? W - 1 - i : i, y = 420 + i / 2 + k * 7;
      rect(x, y, 1, 517 - y, 212);
      if (i % 12 == 1)
        tree(x, y + 5, (168 - i) * (5 + rnd(6)) / 12, 212);
    }
  rect(0, 559, W, HEIGHT - 559, BG);
}
