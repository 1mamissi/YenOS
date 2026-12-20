// Small offline document reader plus an optional external Chromium display.
// The local format is line oriented. Only h, p, a and code are understood.
static const char *docs[] = {"<h>YEN://HOME\n"
                             "<p>LOCAL PAGES\n"
                             "<a1>QUICK SETTINGS\n"
                             "<a2>SCRIPT\n"
                             "<a3>WEB\n",
                             "<h>QUICK SETTINGS\n"
                             "<p>F1  /  NOTES\n"
                             "<p>F4  /  TERM\n"
                             "<p>F7  /  WEB\n"
                             "<p>F9  /  CLOSE TAB\n"
                             "<p>F10 /  SAVE NOTES\n"
                             "<a0>YEN://HOME\n",
                             "<h>SCRIPT\n"
                             "<p>HELP FOR COMMANDS\n"
                             "<code>EDIT\n"
                             "<code>ECHO HELLO SID\n"
                             "<code>RUN\n"
                             "<a4>TERM\n"
                             "<a0>YEN://HOME\n",
                             "<h>WEB\n"
                             "<p>EXTERNAL CHROMIUM\n"
                             "<p>PC  /  LINUX\n"
                             "<code>PYTHON3 SRC/BRIDGE/RUN.PY\n"
                             "<p>ANDROID  /  WEBVIEW\n"
                             "<a0>YEN://HOME\n"};
static void localPage(int x, int y) {
  int *page = state(WEB);
  const char *p = docs[(U)*page < 4 ? *page : 0];
  for (int row = 0; *p && row < 8; row++) {
    char tag = p[1], line[33];
    int dest = tag == 'a' ? p[2] - '0' : -1;
    while (*p && *p != '>')
      p++;
    if (*p)
      p++;
    int n = 0, top = 245 + row * 65;
    while (*p && *p != 10 && n < 32)
      line[n++] = *p++;
    line[n] = 0;
    if (*p)
      p++;
    if (y >= 0) {
      if (tag == 'a' && x >= 22 && x < 410 && y >= top && y < top + 46) {
        if (dest == 4)
          openapp(SHELL);
        else
          *page = dest;
        return;
      }
    } else if (tag == 'a')
      button(22, top, 388, line, CARD);
    else
      text(30, top + 16, line, tag == 'h' ? 3 : 2,
           tag == 'h'   ? MINT
           : tag == 'c' ? GOLD
                        : WHITE);
  }
}
// BAR2 header as 32-bit words. [0] magic, [1] published frame, [2] visibility,
// [3,4] event ring counters, [5] host status, [6,7] guest/host generation.
// [8] 1 when address entry is enabled. The guest never submits host commands.
#define CTRL ((volatile U *)displayLink)
static int linked(void) { return displayLink && CTRL[0] == 0x59454e34; }
static U shown, lastStatus, session;
static int webPalette, editing;
static void webInit(int isOpen) {
  editing = 0;
  if (!linked())
    return;
  CTRL[2] = 0;
  for (int i = 0; i < 128; i++)
    displayLink[512 + i] = 0;
  if (isOpen) {
    session = CTRL[6] + 1;
    CTRL[6] = session;
    shown = lastStatus = 0;
  }
}
static int readyWeb(void) {
  return linked() && CTRL[7] == session && CTRL[5] == 1 && CTRL[1];
}
static void webPoll(void) {
  if (!linked())
    return;
  int show = app == WEB && !panel;
  if (show && (CTRL[1] != shown || CTRL[5] != lastStatus)) {
    shown = CTRL[1];
    lastStatus = CTRL[5];
    redraw = 1;
  }
  CTRL[9] = english;
  CTRL[2] = show ? 1 : alive(WEB) ? 2 : 0;
}
static void webEvent(U e) {
  if (!readyWeb())
    return;
  U head = CTRL[3];
  if (head - CTRL[4] >= 64)
    return;
  CTRL[16 + (head & 63)] = e;
  CTRL[3] = head + 1;
}
static void webText(int k) {
  volatile B *entry = displayLink + 512;
  if (!editing) {
    if (k >= 1 && k < 127)
      webEvent(0x20000000u | k);
    return;
  }
  if (k == 10) {
    entry[editing - 1] = 0;
    editing = 0;
    webEvent(6);
  } else if (k == 8 && editing > 1)
    entry[--editing - 1] = 0;
  else if (k > 32 && k < 127 && editing < 127) {
    entry[editing - 1] = (B)k;
    entry[editing++] = 0;
  }
  redraw = 1;
}
static void webClick(int x, int y) {
  if (!linked()) {
    localPage(x, y);
    return;
  }
  if (!readyWeb())
    return;
  if (y >= 167 && y < 215) {
    if (CTRL[8]) {
      editing = 1;
      displayLink[512] = 0;
      redraw = 1;
    }
    return;
  }
  editing = 0;
  if (y >= 220 && y < 724)
    webEvent(0x10000000u | ((y - 220) << 10) | x);
  if (y >= 735 && y < 785)
    webEvent(1 + x * 5 / W);
}
static void webDraw(void) {
  if (!linked()) {
    box(22, 172, 388, 46, 12, CARD);
    mid(216, 188, touch ? "ANDROID / WEBVIEW" : "OFFLINE / YENOS", 2, MUTED);
    localPage(-1, -1);
    return;
  }
  if (!readyWeb()) {
    mid(216, 340, "CHROMIUM", 4, MINT);
    mid(216, 418, CTRL[5] == 2 ? "START FAILED" : "STARTING", 2, MUTED);
    return;
  }
  box(8, 167, 416, 45, 12, CARD);
  char bar[34];
  int n = 0;
  volatile B *p = displayLink + (editing ? 512 + max(0, editing - 32) : 768);
  while (n < 31 && p[n]) {
    bar[n] = (p[n] >= 32 && p[n] < 127) ? p[n] : '?';
    n++;
  }
  if (editing)
    bar[n++] = '_';
  bar[n] = 0;
  phrase(22, 182, bar, 2, editing ? GOLD : MINT);
  U seq = CTRL[1];
  copy(fb + 220 * W, (const B *)displayLink + 4096 + ((seq & 1) << 18),
       504 * W);
  const char *actions[] = {"<", "HOME", "RELOAD", "UP", "DOWN"};
  for (int i = 0; i < 5; i++)
    button(4 + i * 86, 736, 79, actions[i], i == 1 ? MINT : CARD);
}
static void browserPalette(void) {
  int on = app == WEB && readyWeb();
  if (on == webPalette)
    return;
  webPalette = on;
  if (!on) {
    palette();
    return;
  }
  for (int i = 0; i < 216; i++)
    pal(16 + i, ((i / 36) * 51 << 16) | ((i / 6 % 6) * 51 << 8) | (i % 6) * 51);
}
