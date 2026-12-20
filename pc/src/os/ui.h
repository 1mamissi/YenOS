#include "web.h"
static void icon(int x, int y, int n) {
  int c = accent[n];
  box(x - 31, y - 31, 62, 62, 17, c);
  switch (n) {
  case NOTES:
    box(x - 16, y - 18, 32, 36, 4, WHITE);
    for (int i = 0; i < 3; i++)
      rect(x - 10, y - 10 + i * 8, 20 - i * 3, 3, INK);
    break;
  case FILES:
    box(x - 19, y - 14, 17, 12, 3, INK);
    box(x - 19, y - 9, 38, 24, 4, INK);
    box(x - 19, y - 4, 38, 19, 3, WHITE);
    break;
  case CALC:
    box(x - 16, y - 19, 32, 38, 5, INK);
    rect(x - 10, y - 13, 20, 7, c);
    for (int j = 0; j < 6; j++)
      dot(x - 8 + j % 3 * 8, y + 2 + j / 3 * 8, 2, WHITE);
    break;
  case WEB:
    dot(x, y, 21, INK);
    dot(x, y, 17, c);
    box(x - 9, y - 20, 18, 40, 9, INK);
    box(x - 6, y - 17, 12, 34, 6, c);
    rect(x - 18, y - 2, 36, 4, INK);
    break;
  case SHELL:
    box(x - 21, y - 15, 42, 30, 5, INK);
    text(x - 13, y - 7, ">_", 2, c);
    break;
  case CLOCK:
    dot(x, y, 20, WHITE);
    rect(x - 2, y - 13, 4, 15, INK);
    rect(x, y - 2, 11, 4, INK);
    break;
  case PREFS:
    for (int j = -1; j < 2; j++) {
      rect(x - 17, y + 11 * j - 1, 34, 3, INK);
      dot(x + (j ? 7 : -7), y + 11 * j, 5, INK);
      dot(x + (j ? 7 : -7), y + 11 * j, 2, WHITE);
    }
    break;
  }
}
static void cross(int x, int y, int col) {
  for (int i = -6; i <= 6; i++) {
    rect(x + i - 1, y + i - 1, 3, 3, col);
    rect(x - i - 1, y + i - 1, 3, 3, col);
  }
}
static void home(void) {
  landscape();
  char time[] = "00:00", date[] = "00 / 00 / 2000";
  two(time, rtc(4));
  two(time + 3, rtc(2));
  two(date, rtc(8));
  two(date + 5, rtc(7));
  two(date + 12, rtc(9));
  int y = count > 3 ? 195 : count ? 156 : 121;
  mid(217, y + 4, time, 11, 209);
  mid(216, y, time, 11, WHITE);
  if (!english) {
    char stamp[] = "2000?00?00?";
    stamp[2] = date[12];
    stamp[3] = date[13];
    stamp[4] = DATE[0];
    stamp[5] = date[0];
    stamp[6] = date[1];
    stamp[7] = DATE[1];
    stamp[8] = date[5];
    stamp[9] = date[6];
    stamp[10] = DATE[2];
    mid(216, y + 102, stamp, 2, WHITE);
  } else
    mid(216, y + 102, date, 2, WHITE);
  box(12, 506, 408, 279, 28, BG);
  for (int i = 0; i < 6; i++) {
    int x = 85 + i % 3 * 131, iy = 569 + i / 3 * 125;
    int a = i == 3 ? WEB : i + 1;
    icon(x, iy, a);
    mid(x, iy + 43, names[a], 2, WHITE);
    if (alive(a))
      dot(x + 40, iy - 23, 4, accent[a]);
  }
}
static int tabw(void) { return count > 6 ? 105 : 139; }
static int tabx(int i) {
  return (count > 6 ? 8 : 9) + i % (count > 6 ? 4 : 3) * tabw();
}
static int taby(int i) { return 57 + i / (count > 6 ? 4 : 3) * 54; }
static void top(void) {
  if (app == HOME)
    rect(0, 0, W, 53, 16);
  text(22, 22, "YENOS", 2, WHITE);
  text(94, 22, "0.5", 2, MINT);
  char time[] = "00:00";
  two(time, rtc(4));
  two(time + 3, rtc(2));
  text(226, 22, time, 2, WHITE);
  box(310, 6, 114, 43, 12, app == SHELL ? MINT : CARD);
  mid(367, 20, app == SHELL ? "< EXIT" : ">_ TERM", 2,
      app == SHELL ? INK : MINT);
  for (int i = 0; i < count; i++) {
    int n = tabs[i], x = tabx(i), y = taby(i), w = tabw(), sel = app == n;
    box(x, y, w - 4, 48, 12, sel ? accent[n] : CARD);
    const char *label = names[n];
    if (!english && n != USERAPP) {
      if (n == WEB)
        label = TABWEB;
      if (n == CALC)
        label = TABMATH;
      mid(x + (w - 47) / 2, y + 17, label, 2, sel ? INK : WHITE);
    } else if (count > 6 && len(label) > 4) {
      for (int j = 0; j < 5; j++)
        letter(x + 2 + 11 * j, y + 17, label[j], 2, sel ? INK : WHITE);
    } else
      text(x + (count > 6 ? 7 : 13), y + 17, label, 2, sel ? INK : WHITE);
    rect(x + w - 47, y + 14, 1, 20, sel ? INK : EDGE);
    cross(x + w - 25, y + 24, sel ? INK : MUTED);
  }
}
static void nav(void) {
  rect(0, 799, W, 65, INK);
  for (int i = 0; i < 10; i++) {
    rect(63 + i, 830 - i, 4, 4, MUTED);
    rect(63 + i, 830 + i, 4, 4, MUTED);
  }
  box(184, 829, 64, 6, 3, WHITE);
  box(340, 817, 35, 30, 7, app == RECENT ? MINT : EDGE);
  mid(357, 825, num(count), 2, app == RECENT ? INK : WHITE);
}
static const char *kb[] = {"1234567890", "QWERTYUIOP", "ASDFGHJKL", "ZXCVBNM",
                           "1234567890", "!@#$%*/-+=", "()[]_.,;?", ":'<>+-/"};
static int startx(int j) { return j == 2 ? 28 : j == 3 ? 6 : 7; }
static void keyboard(void) {
  for (int j = 0; j < 4; j++) {
    const char *s = kb[nums * 4 + j];
    int y = 511 + 55 * j;
    for (int i = 0; s[i]; i++) {
      int x = startx(j) + i * 42;
      box(x, y, 39, 49, 9, j ? EDGE : CARD);
      letter(x + 12, y + 14, s[i], 3, WHITE);
    }
  }
  button(301, 677, 124, "DEL", PINK);
  button(7, 733, 88, nums ? "ABC" : "#+?", CARD);
  button(101, 733, 154, "SPACE", EDGE);
  button(261, 733, 164, app == SHELL ? "RUN" : "RETURN", MINT);
}
// Show a tail of at most 10 rows while retaining a complete 440-byte note.
static int lines(const char *s, int x, int y, int width, int height, int col) {
  int i = 0, row = 0;
  for (int pass = 0; pass < 2; pass++) {
    int skip = pass ? max(0, row + 1 - height) : 0;
    i = row = 0;
    for (const char *p = s; *p; p++) {
      if (pass && row >= skip && *p != 10)
        letter(x + 12 * i, y + 22 * (row - skip), *p, 2, col);
      if (*p == 10 || ++i >= width)
        row++, i = 0;
    }
  }
  return y + 22 * min(row, height - 1);
}
static void editor(void) {
  Edit *e = state(NOTES);
  char *p = e->data[e->slot].bytes;
  if (e->slot == 2) {
    text(17, 191, "MAIN.YSH", 2, GOLD);
    button(120, 175, 69, pkgHeader(p) ? "ADD" : "RUN", MINT);
  } else {
    text(22, 191, "0", 2, GOLD);
    text(34, 191, num(e->slot + 1), 2, GOLD);
    text(46, 191, ".TXT", 2, GOLD);
  }
  button(195, 175, 102, "FILES", CARD);
  button(305, 175, 107, "SAVE", MINT);
  box(17, 235, 398, 258, 18, CARD);
  int y = lines(p, 32, 251, 30, 10, WHITE), i = 0;
  for (int j = 0; p[j]; j++)
    if (p[j] == 10 || ++i >= 30)
      i = 0;
  rect(33 + i * 12, y, 2, 16, MINT);
  text(33, 463,
       e->notice == 4      ? "SAVE DRAFT FIRST"
       : e->notice == 2    ? "DISK ERROR"
       : e->dirty[e->slot] ? "UNSAVED"
       : e->notice         ? "SAVED"
                           : "READY",
       2, e->dirty[e->slot] ? PEACH : MINT);
  text(284, 463, num(len(p)), 2, MUTED);
  text(331, 463, "/440", 2, DIM);
  keyboard();
}
static void files(void) {
  text(23, 196, "FILES", 4, WHITE);
  text(24, 253, mounted ? "YENFS   /   LOCAL" : "DISK OFFLINE", 2, MINT);
  if (touch)
    button(277, 190, 137, "IMPORT", MINT);
  box(18, 679, 396, 88, 15, CARD);
  text(39, 698, pkg[0] ? pkg : "APP SLOT", 3, PEACH);
  text(39, 734, pkg[0] ? "TAP TO OPEN" : "LOAD A .YPK IN MAIN.YSH", 2, MUTED);
  if (pkg[0])
    letter(366, 716, '>', 3, MINT);
  Listing *f = state(FILES);
  for (int i = 0; i < 3; i++) {
    int y = 310 + 119 * i;
    int d = alive(NOTES) && ((Edit *)state(NOTES))->dirty[i];
    if (alive(NOTES))
      f->bytes[i] = len(((Edit *)state(NOTES))->data[i].bytes);
    else {
      Block b;
      int ok = mounted && sector(i + 1, &b, 0);
      b.bytes[440] = 0;
      f->bytes[i] = ok ? len(b.bytes) : 0;
    }
    box(18, y, 396, 103, 16, CARD);
    box(37, y + 27, 39, 48, 6, BLUE);
    rect(46, y + 40, 20, 3, INK);
    rect(46, y + 52, 14, 3, INK);
    text(100, y + 25,
         i == 2   ? "MAIN.YSH"
         : i == 1 ? "02.TXT"
                  : "01.TXT",
         3, WHITE);
    text(100, y + 62, num(f->bytes[i]), 2, MUTED);
    text(149, y + 62, d ? "BYTES  /  DRAFT" : "BYTES", 2, d ? PEACH : MUTED);
    letter(366, y + 40, '>', 3, MINT);
  }
}
static void calculator(void) {
  Arithmetic *a = state(CALC);
  box(18, 180, 396, 124, 18, CARD);
  text(37, 201, "INTEGER", 2, MUTED);
  if (a->op)
    letter(374, 201, a->op, 3, LILAC);
  const char *s = a->err ? "ERROR" : num(a->val);
  text(391 - len(s) * 36, 240, s, 6, WHITE);
  for (int i = 0; i < 16; i++) {
    int x = 18 + i % 4 * 101, y = 323 + i / 4 * 116;
    int c = i == 14 ? MINT : i == 13 ? PINK : i % 4 == 3 ? LILAC : CARD;
    box(x, y, 93, 106, 18, c);
    letter(x + 36, y + 39, ops[i], 4, c == CARD ? WHITE : INK);
  }
}
static void terminal(void) {
  Prompt *t = state(SHELL);
  box(16, 179, 400, 314, 17, INK);
  text(36, 208, "YEN / ROOT", 2, MINT);
  button(170, 193, 66, "AI", MINT);
  button(244, 193, 150, "SCRIPT", CARD);
  const char *translated = localized(t->reply);
  if (translated != t->reply) {
    int tx = 36, ty = 265;
    for (; *translated; translated++) {
      int step = widthOf((B)*translated, 2);
      if (*translated == 10 || tx + step > 394) {
        tx = 36;
        ty += 30;
      }
      if (*translated != 10 && ty <= 338) {
        symbol(tx, ty, (B)*translated, 2, WHITE);
        tx += step;
      }
    }
  } else
    lines(t->reply, 36, 274, 29, 4, WHITE);
  text(36, 365, ">", 2, MINT);
  text(58, 365, t->line, 2, WHITE);
  rect(58 + 12 * len(t->line), 382, 10, 3, MINT);
  button(31, 427, 94, "HELP", CARD);
  button(134, 427, 78, "SYS", CARD);
  button(220, 427, 82, "MEM", CARD);
  button(311, 427, 88, "LS", CARD);
  keyboard();
}
static void clockface(void) {
  Watch *w = state(CLOCK);
  U n = (w->elapsed + (w->run ? now() - w->start : 0)) / 10;
  char s[] = "00:00.0";
  two(s, n / 600);
  two(s + 3, n / 10 % 60);
  s[6] = '0' + n % 10;
  dot(216, 399, 173, CARD);
  for (int i = 0; i < 61; i++)
    rect(66 + i * 5, 619, 3, i % 5 ? 7 : 14,
         i <= (int)(n / 10 % 60) ? PINK : EDGE);
  mid(216, 315, "STOPWATCH", 2, MUTED);
  mid(216, 373, s, 7, WHITE);
  mid(216, 463, w->run ? "RUNNING" : "PAUSED", 2, PINK);
  button(35, 688, 176, w->run ? "PAUSE" : "START", PINK);
  button(220, 688, 176, "RESET", CARD);
}
static void setup(void) {
  text(24, 196, "SETTINGS", 4, WHITE);
  text(24, 254, "LANGUAGE", 2, MUTED);
  button(24, 285, 187, ZH, english ? CARD : MINT);
  button(221, 285, 187, "ENGLISH", english ? MINT : CARD);
  text(24, 365, "WALLPAPER", 2, MUTED);
  button(24, 398, 187, "DUSK", theme ? CARD : PEACH);
  button(221, 398, 187, "LAGOON", theme ? MINT : CARD);
  box(20, 470, 392, 175, 18, CARD);
  text(42, 493, "YENOS 0.5  /  X86", 2, WHITE);
  text(42, 532, "TAB DATA", 2, MUTED);
  text(230, 532, num(used), 2, MINT);
  text(298, 532, "BYTES", 2, MINT);
  text(42, 572, "VIDEO", 2, MUTED);
  text(230, 572, "432 X 864", 2, WHITE);
  text(42, 611, "UPTIME IN SEC", 2, MUTED);
  text(230, 611, num(now() / 100), 2, WHITE);
  text(28, 674, "X CLOSES A TAB AND CLEARS", 2, PEACH);
  text(28, 706, "ITS UNSAVED WORK.", 2, PEACH);
  if (((Options *)state(PREFS))->status)
    text(28, 751, "DISK WRITE FAILED", 2, PINK);
}
static void tablist(void) {
  text(24, 190, "OPEN TABS", 4, WHITE);
  if (!count)
    mid(216, 370, "NO OPEN TABS", 2, MUTED);
  for (int i = 0; i < count; i++) {
    int y = 238 + i * 69;
    box(18, y, 396, 61, 13, CARD);
    box(36, y + 14, 32, 32, 8, accent[tabs[i]]);
    text(90, y + 20, names[tabs[i]], 3, WHITE);
    cross(373, y + 30, PINK);
  }
}
static void overlay(void) {
  box(12, 55, 408, 333, 24, INK);
  text(36, 85, "QUICK SETTINGS", 3, WHITE);
  cross(384, 95, MUTED);
  button(32, 148, 177, theme ? "LAGOON" : "DUSK", PEACH);
  button(219, 148, 180, "SAVE NOTES", MINT);
  button(32, 210, 177, "TABS", CARD);
  button(219, 210, 180, "SETTINGS", CARD);
  text(36, 288, mounted ? "LOCAL DISK ONLINE" : "DISK OFFLINE", 2, MINT);
  text(36, 333, "LIVE TAB BYTES", 2, MUTED);
  text(312, 333, num(used), 2, WHITE);
}
static void draw(void) {
  browserPalette();
  if (app == HOME)
    home();
  else {
    rect(0, 0, W, HEIGHT, BG);
    switch (app) {
    case NOTES:
      editor();
      break;
    case FILES:
      files();
      break;
    case CALC:
      calculator();
      break;
    case SHELL:
      terminal();
      break;
    case CLOCK:
      clockface();
      break;
    case PREFS:
      setup();
      break;
    case WEB:
      webDraw();
      break;
    case USERAPP: {
      Program *p = state(USERAPP);
      text(35, 207, pkg, 4, PEACH);
      box(20, 295, 392, 238, 18, CARD);
      lines(p->log, 45, 335, 28, 8, WHITE);
      button(24, 578, 184, "A", MINT);
      button(224, 578, 184, "B", GOLD);
      button(24, 657, 384, "RESET", CARD);
      break;
    }
    case RECENT:
      tablist();
      break;
    }
  }
  top();
  nav();
  if (panel)
    overlay();
}
static int mx = 217, my = 400;
static int hit(int x, int y, int w, int h) {
  return mx >= x && mx < x + w && my >= y && my < y + h;
}
static void changeTheme(int k) {
  int ok = settheme(k);
  if (alive(PREFS))
    ((Options *)state(PREFS))->status = !ok;
  palette();
  webPalette = 0;
  redraw = 1;
}
static void click(void) {
  redraw = 1;
  if (my < 53) {
    if (mx >= 300) {
      panel = 0;
      toggleTerminal();
    } else
      panel = !panel;
    return;
  }
  if (panel) {
    panel = 0;
    if (hit(32, 148, 177, 46))
      changeTheme(!theme);
    if (hit(219, 148, 180, 46))
      saveNotes();
    if (hit(32, 210, 177, 46))
      openapp(RECENT);
    if (hit(219, 210, 180, 46))
      openapp(PREFS);
    return;
  }
  if (my >= 794) {
    if (mx < 144)
      back();
    else
      openapp(mx < 288 ? HOME : RECENT);
    return;
  }
  for (int i = 0; i < count; i++) {
    int x = tabx(i), y = taby(i);
    if (hit(x, y, tabw() - 4, 48)) {
      if (mx - x >= tabw() - 47)
        closeTab(i);
      else
        openapp(tabs[i]);
      return;
    }
  }
  if (app == HOME) {
    for (int i = 0; i < 6; i++)
      if (hit(25 + i % 3 * 131, 514 + i / 3 * 125, 120, 117)) {
        openapp(i == 3 ? WEB : i + 1);
        return;
      }
  } else if (app == WEB) {
    webClick(mx, my);
  } else if (app == RECENT) {
    for (int i = 0; i < count; i++)
      if (hit(18, 238 + i * 69, 396, 61)) {
        if (mx >= 332)
          closeTab(i);
        else
          openapp(tabs[i]);
        return;
      }
  } else if (app == USERAPP) {
    if (hit(24, 578, 184, 46))
      runPackage(1);
    if (hit(224, 578, 184, 46))
      runPackage(2);
    if (hit(24, 657, 384, 46))
      runPackage(0);
  } else if (app == FILES) {
    if (touch && hit(277, 190, 137, 46))
      out(0x5e0, 1);
    if (hit(18, 679, 396, 88)) {
      if (pkg[0])
        openapp(USERAPP);
      else
        editScript();
      return;
    }
    for (int i = 0; i < 3; i++)
      if (hit(18, 310 + 119 * i, 396, 103)) {
        inputChar('1' + i);
        return;
      }
  } else if (app == SHELL || app == NOTES) {
    if (app == SHELL && hit(170, 193, 66, 46)) {
      Prompt *t = state(SHELL);
      if (!t->line[0]) {
        t->line[0] = 'A';
        t->line[1] = 'I';
        t->line[2] = ' ';
        t->line[3] = 0;
      }
      t->reply[0] = 0;
      append(t->reply, "AI CHECK RAM / AI LIST FILES");
      return;
    }
    if (app == SHELL && hit(244, 193, 150, 46)) {
      editScript();
      return;
    }
    if (app == NOTES) {
      if (hit(120, 175, 69, 46) && ((Edit *)state(NOTES))->slot == 2) {
        runText();
        return;
      }
      if (hit(195, 175, 102, 46)) {
        openapp(FILES);
        return;
      }
      if (hit(305, 175, 107, 46)) {
        saveNotes();
        return;
      }
    } else if (hit(31, 427, 368, 46)) {
      const char *cmd = mx < 130   ? "HELP"
                        : mx < 216 ? "SYS"
                        : mx < 306 ? "MEM"
                                   : "LS";
      Prompt *t = state(SHELL);
      copy((B *)t->line, (const B *)cmd, len(cmd) + 1);
      command();
      return;
    }
    for (int j = 0; j < 4; j++) {
      const char *s = kb[nums * 4 + j];
      for (int i = 0; s[i]; i++)
        if (hit(startx(j) + i * 42, 509 + 55 * j, 42, 54)) {
          inputChar(s[i]);
          return;
        }
    }
    if (hit(301, 677, 124, 46))
      inputChar(8);
    if (hit(7, 733, 88, 46))
      nums = !nums;
    if (hit(101, 733, 154, 46))
      inputChar(' ');
    if (hit(261, 733, 164, 46))
      inputChar(10);
  } else if (app == CLOCK) {
    if (hit(35, 688, 176, 46))
      watch(0);
    if (hit(220, 688, 176, 46))
      watch(1);
  } else if (app == PREFS) {
    if (hit(24, 285, 187, 46) || hit(221, 285, 187, 46)) {
      english = mx > 215;
      ((Options *)state(PREFS))->status = !settheme(theme);
      return;
    }
    if (hit(24, 398, 187, 46))
      changeTheme(0);
    if (hit(221, 398, 187, 46))
      changeTheme(1);
  } else if (app == CALC) {
    for (int i = 0; i < 16; i++)
      if (hit(18 + i % 4 * 101, 323 + i / 4 * 116, 93, 106)) {
        inputChar(ops[i]);
        return;
      }
  }
}
static void key(int k) {
  if (k == 27 && app == WEB && !panel) {
    if (editing) {
      editing = 0;
      redraw = 1;
      return;
    }
    if (!linked() && *(int *)state(WEB)) {
      *(int *)state(WEB) = 0;
      redraw = 1;
      return;
    }
  }
  if (k == 27) {
    back();
    return;
  }
  if (k == 9) {
    openapp(RECENT);
    return;
  }
  if (k == 128) {
    openapp(HOME);
    return;
  }
  if (k == 129) {
    panel = !panel;
    redraw = 1;
    return;
  }
  if (k == 130) {
    saveNotes();
    return;
  }
  if (k >= 131 && k <= 136) {
    openapp(k - 130);
    return;
  }
  if (k == 138) {
    toggleTerminal();
    return;
  }
  if (k == 139) {
    openapp(WEB);
    return;
  }
  if (k == 137) {
    for (int i = 0; i < count; i++)
      if (tabs[i] == app) {
        closeTab(i);
        return;
      }
    return;
  }
  if (panel) {
    panel = 0;
    redraw = 1;
    return;
  }
  if (app == WEB && linked()) {
    webText(k);
    return;
  }
  if (k >= 'a' && k <= 'z')
    k -= 32;
  inputChar(k);
}
