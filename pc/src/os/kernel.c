#include "base.h"
#include "board.h"
#include "gfx.h"
#include "state.h"
#include "ui.h"
extern B zero_start[], zero_end[];
static B under[16][12];
static void pointer(int painting) {
  for (int i = 0; i < 16; i++)
    for (int j = 0; j <= i * 2 / 3; j++)
      if (mx + j < W && my + i < HEIGHT) {
        B *px = fb + (my + i) * W + mx + j;
        if (painting) {
          under[i][j] = *px;
          *px = !j || j == i * 2 / 3 || i == 15 ? INK : WHITE;
        } else
          *px = under[i][j];
      }
}
static void ps2(void) {
  static B pkt[3], idx, down, shift;
  static const char codes[] =
      "  1234567890-=  QWERTYUIOP[]  ASDFGHJKL;'  \\ZXCVBNM,./";
  for (int i = 0; i < 64; i++) {
    B s = in(0x64);
    if (!(s & 1))
      break;
    int k = in(0x60);
    if (s & 32) {
      if (!idx && !(k & 8))
        continue;
      pkt[idx++] = k;
      if (idx == 3) {
        idx = 0;
        mx = max(0, min(W - 1, mx + pkt[1] - (pkt[0] & 16 ? 256 : 0)));
        my = max(0, min(HEIGHT - 1, my - pkt[2] + (pkt[0] & 32 ? 256 : 0)));
        if (!down && (pkt[0] & 1))
          click();
        down = pkt[0] & 1;
      }
      continue;
    }
    if (k == 42 || k == 54 || k == 170 || k == 182) {
      shift = k < 128;
      continue;
    }
    if (k >= 128)
      continue;
    if (k == 1)
      key(27);
    else if (k == 15)
      key(9);
    else if (k == 28)
      key(10);
    else if (k == 14)
      key(8);
    else if (k == 57)
      key(32);
    else if (k == 55)
      key('*');
    else if (k == 88)
      key(129);
    else if (k == 68)
      key(130);
    else if (k == 65)
      key(139);
    else if (k == 67)
      key(137);
    else if (k >= 59 && k <= 64)
      key(k - 59 + 131);
    else if (shift && k >= 2 && k <= 13)
      key("!@#$%^&*()_+"[k - 2]);
    else if (k < (int)sizeof(codes) - 1 && codes[k] != ' ') {
      int ch = codes[k];
      if (app == WEB && linked()) {
        if (ch >= 'A' && ch <= 'Z' && !shift)
          ch += 32;
        if (shift && k == 39)
          ch = ':';
        if (shift && k == 53)
          ch = '?';
      }
      key(ch);
    }
  }
}
__attribute__((section(".entry"))) void kernel(void) {
  fill(zero_start, zero_end - zero_start, 0);
  board();
  video();
  mount();
  trace(mounted ? "ATA / OK" : "ATA / NO STORE");
  nativeType = touch && inl(0x5e4) == 1;
  readPackage();
  palette();
  inputinit();
  timer();
  trace("CORE / READY");
  U stamp = 0;
  int lastClock = -1;
  for (;;) {
    if (!touch) {
      if (!redraw)
        pointer(0);
      ps2();
    } else {
      U e = inl(0x5d4);
      if (e >> 31) {
        mx = e & 65535;
        my = (e >> 16) & 32767;
        click();
      } else if (e == 140)
        importDraft();
      else if (e)
        key(e);
    }
    U step = running() ? 10 : 100;
    U t = now() / step;
    if (touch || t != stamp) {
      stamp = t;
      int wall = rtc(4) * 60 + rtc(2);
      if ((running() && !panel) || app == PREFS || wall != lastClock)
        redraw = 1;
      lastClock = wall;
    }
    webPoll();
    if (redraw) {
      out(0xe9, '0' + app);
      draw();
      redraw = 0;
      if (touch)
        out(0x5d4, 1);
    }
    if (touch)
      out(0x5dc,
          (english << 2) | (alive(WEB) ? 2 : 0) | (app == WEB && !panel));
    if (!touch)
      pointer(1);
    else
      out(0x5d8, running() && !panel ? 1 : app == PREFS ? 2 : 0);
    asm volatile("hlt" ::: "memory");
  }
}
