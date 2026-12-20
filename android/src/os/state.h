// All live tab-local data share a compact, bounded pool. No timer thread or
// page per tab.
enum { HOME, NOTES, FILES, CALC, SHELL, CLOCK, PREFS, WEB, USERAPP, RECENT };
static char pkg[6];
static const char *names[] = {"HOME",  "NOTES", "FILES", "CALC", "TERM",
                              "CLOCK", "SETUP", "WEB",   pkg,    "TABS"};
static const int accent[] = {MINT, GOLD, BLUE, LILAC, MINT,
                             PINK, ICE,  MINT, PEACH, MINT};
typedef struct {
  Block data[3];
  int slot;
  int dirty[3];
  int notice;
} Edit;
typedef struct {
  int val, prev, fresh, err, op;
} Arithmetic;
typedef struct {
  char line[28], reply[82];
} Prompt;
typedef struct {
  U elapsed, start;
  int run;
} Watch;
typedef struct {
  int bytes[3];
} Listing;
typedef struct {
  int status;
} Options;
typedef struct {
  int value;
  char log[88];
} Program;
static const int sizes[] = {0,
                            sizeof(Edit),
                            sizeof(Listing),
                            sizeof(Arithmetic),
                            112,
                            sizeof(Watch),
                            sizeof(Options),
                            4,
                            sizeof(Program)};
static B arena[1824] __attribute__((aligned(4)));
static int offset[9], tabs[8], count, used, app, panel, nums, redraw = 1;
static void *state(int id) { return arena + offset[id]; }
static int termFrom;
static void webInit(int isOpen);
static void runPackage(int button);
static void openapp(int id) {
  if (id == SHELL && app != SHELL)
    termFrom = app;
  panel = 0;
  nums = 0;
  redraw = 1;
  app = id;
  if (id == HOME || id == RECENT)
    return;
  for (int i = 0; i < count; i++)
    if (tabs[i] == id)
      return;
  if (used + sizes[id] > (int)sizeof(arena)) {
    app = HOME;
    return;
  }
  tabs[count++] = id;
  offset[id] = used;
  used += sizes[id];
  if (id == NOTES) {
    Edit *e = state(id);
    if (mounted)
      for (int j = 0; j < 3; j++) {
        sector(j + 1, &e->data[j], 0);
        e->data[j].bytes[440] = 0;
      }
  }
  if (id == WEB)
    webInit(1);
  if (id == USERAPP)
    runPackage(0);
  if (id == SHELL) {
    Prompt *t = state(id);
    const char *s = "HELP FOR COMMANDS\nEDIT FOR MAIN.YSH";
    copy((B *)t->reply, (const B *)s, len(s) + 1);
  }
}
static int alive(int id) {
  for (int i = 0; i < count; i++)
    if (tabs[i] == id)
      return 1;
  return 0;
}
static void closeTab(int i) {
  if (i < 0 || i >= count)
    return;
  int id = tabs[i], a = offset[id], n = sizes[id];
  if (id == WEB)
    webInit(0);
  // The next region is always higher in memory, so forward copy handles
  // overlap.
  copy(arena + a, arena + a + n, used - a - n);
  used -= n;
  fill(arena + used, n, 0);
  offset[id] = 0;
  count--;
  for (int j = i; j < count; j++) {
    tabs[j] = tabs[j + 1];
    offset[tabs[j]] -= n;
  }
  tabs[count] = 0;
  if (app == id) {
    int next = count ? tabs[min(i, count - 1)] : HOME;
    if (id == SHELL)
      next = alive(termFrom) ? termFrom : HOME;
    openapp(next);
  }
  if (!count && app == RECENT)
    openapp(HOME);
  redraw = 1;
}
static void saveNotes(void) {
  if (!alive(NOTES))
    return;
  Edit *e = state(NOTES);
  e->notice = 1;
  for (int i = 0; i < 3; i++)
    if (e->dirty[i]) {
      if (sector(i + 1, &e->data[i], 1))
        e->dirty[i] = 0;
      else
        e->notice = 2;
    }
  redraw = 1;
}
static const char ops[] = "789/456*123-0C=+";
static void calc(char c) {
  Arithmetic *a = state(CALC);
  if (c == 'C') {
    fill((B *)a, sizeof(*a), 0);
    return;
  }
  if (a->err)
    return;
  int v = a->val, p = a->prev;
  if (c >= '0' && c <= '9') {
    if (a->fresh)
      v = 0;
    if (v < 10000000)
      v = v * 10 + c - '0';
    a->val = v;
    a->fresh = 0;
    return;
  }
  if (!(c == '=' || c == '+' || c == '-' || c == '*' || c == '/'))
    return;
  if (a->op && !a->fresh) {
    switch (a->op) {
    case '+':
      v += p;
      break;
    case '-':
      v = p - v;
      break;
    case '*':
      if (v && abs(p) > 99999999 / abs(v))
        a->err = 1;
      else
        v *= p;
      break;
    case '/':
      if (!v)
        a->err = 1;
      else
        v = p / v;
      break;
    }
    if (abs(v) > 99999999)
      a->err = 1;
  }
  a->val = a->prev = v;
  a->op = c == '=' ? 0 : c;
  a->fresh = 1;
}
#include "script.h"
static void watch(int reset) {
  Watch *w = state(CLOCK);
  U n = now();
  if (reset) {
    w->elapsed = w->run = 0;
    return;
  }
  if (w->run)
    w->elapsed += n - w->start;
  else
    w->start = n;
  w->run = !w->run;
}
static int running(void) {
  return app == CLOCK && ((Watch *)state(CLOCK))->run;
}
static void back(void) {
  if (panel)
    panel = 0;
  else if (app == SHELL)
    closeId(SHELL);
  else if (app == NOTES && alive(FILES))
    openapp(FILES);
  else
    openapp(HOME);
  redraw = 1;
}
static void inputChar(int c) {
  redraw = 1;
  if (app == CALC) {
    calc(c == 10 ? '=' : c == 8 ? 'C' : c);
    return;
  }
  if (app == CLOCK) {
    if (c == ' ')
      watch(0);
    if (c == 'R')
      watch(1);
    return;
  }
  if (app == HOME && c >= '1' && c <= '6') {
    openapp(c == '4' ? WEB : c - '0');
    return;
  }
  if (app == FILES && c >= '1' && c <= '3') {
    openapp(NOTES);
    ((Edit *)state(NOTES))->slot = c - '1';
    return;
  }
  if (app != SHELL && app != NOTES)
    return;
  Edit *e = app == NOTES ? state(NOTES) : 0;
  char *p = e ? e->data[e->slot].bytes : ((Prompt *)state(SHELL))->line;
  if (!e && c == 10) {
    command();
    return;
  }
  int n = len(p);
  if (c == 8) {
    if (!n)
      return;
    p[n - 1] = 0;
  } else if ((c >= 32 || c == 10) && n < (e ? 440 : 26)) {
    p[n] = c;
    p[n + 1] = 0;
  } else
    return;
  if (e) {
    e->dirty[e->slot] = 1;
    e->notice = 0;
  }
}
