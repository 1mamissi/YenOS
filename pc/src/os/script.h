// YSH is a bounded command language. There is no raw-memory,
// port, Android, network or host-exec primitive. Packages never auto-run.
static void closeId(int id) {
  for (int i = 0; i < count; i++)
    if (tabs[i] == id) {
      closeTab(i);
      return;
    }
}
static void toggleTerminal(void) {
  if (app == SHELL)
    closeId(SHELL);
  else
    openapp(SHELL);
}
static void editScript(void) {
  openapp(NOTES);
  ((Edit *)state(NOTES))->slot = 2;
}
static int prefix(const char *line, const char *start) {
  while (*start)
    if (*line++ != *start++)
      return 0;
  return 1;
}
static int pkgHeader(const char *p) {
  if (!prefix(p, "YPK1 "))
    return 0;
  int i = 5;
  while (i < 10 &&
         ((p[i] >= 'A' && p[i] <= 'Z') || (p[i] >= '0' && p[i] <= '9')))
    i++;
  return i > 5 && p[i] == 10 && p[i + 1] ? i - 5 : 0;
}
static void readPackage(void) {
  Block b;
  pkg[0] = 0;
  if (!mounted || !sector(5, &b, 0))
    return;
  b.bytes[440] = 0;
  int n = pkgHeader(b.bytes);
  copy((B *)pkg, (B *)b.bytes + 5, n);
  pkg[n] = 0;
}
static void importDraft(void) {
  editScript();
  Edit *e = state(NOTES);
  if (e->dirty[2]) {
    e->notice = 4;
    return;
  }
  for (int i = 0; i <= 440; i++) {
    int c = inl(0x5dc) & 255;
    if (i == 440)
      c = 0;
    e->data[2].bytes[i] = c;
    if (!c)
      break;
  }
  e->dirty[2] = 1;
  e->notice = 0;
}
static void append(char *to, const char *s) {
  int i = len(to);
  if (i && i < 81)
    to[i++] = 10;
  while (*s && i < 81)
    to[i++] = *s++;
  to[i] = 0;
}
#define YEN_GUEST
#define STEPS 512
#define YERR(msg)                                                              \
  do {                                                                         \
    reply[0] = 0;                                                              \
    append(reply, msg);                                                        \
    return;                                                                    \
  } while (0)
#include "intent.h"
#include "ysh.h"
static void runPackage(int button) {
  Block b;
  Program *p = state(USERAPP);
  if (!button)
    p->value = 0;
  if (!sector(5, &b, 0))
    return;
  b.bytes[440] = 0;
  int n = pkgHeader(b.bytes);
  if (n)
    script(b.bytes + n + 6, button, &p->value, p->log);
}
static void runText(void) {
  char *src = ((Edit *)state(NOTES))->data[2].bytes;
  openapp(SHELL);
  Prompt *p = state(SHELL);
  int value = 0;
  if (!pkgHeader(src))
    script(src, 0, &value, p->reply);
  else {
    p->reply[0] = 0;
    if (pkg[0])
      append(p->reply, "SLOT FULL. USE REMOVE IN TERM FIRST.");
    else {
      Block b;
      fill((B *)&b, 512, 0);
      copy((B *)&b, (B *)src, len(src));
      if (sector(5, &b, 1)) {
        readPackage();
        append(p->reply, "INSTALLED. OPEN IN FILES.");
      } else
        append(p->reply, "DISK ERROR");
    }
  }
}
static void command(void) {
  Prompt *t = state(SHELL);
  char *q = t->line;
  const char *s = "UNKNOWN COMMAND";
  if (eq(q, "EXIT")) {
    closeId(SHELL);
    return;
  }
  if (eq(q, "AI"))
    s = "AI CHECK RAM / AI LIST FILES";
  else if (prefix(q, "AI "))
    s = suggest(q + 3);
  else if (eq(q, "TABS")) {
    t->reply[0] = 0;
    for (int i = 0; i < count; i++) {
      int k = len(t->reply), id = tabs[i];
      if (k > 68)
        break;
      if (k)
        t->reply[k++] = ' ';
      t->reply[k++] = names[id][0];
      if (names[id][1])
        t->reply[k++] = names[id][1];
      t->reply[k++] = '=';
      const char *n = num(sizes[id]);
      while (*n)
        t->reply[k++] = *n++;
      t->reply[k] = 0;
    }
    t->line[0] = 0;
    return;
  } else if (eq(q, "HELP"))
    s = "AI TABS MEM SYS ID LS UP ECHO EDIT RUN SAVE KILL NAME REMOVE EXIT "
        "HOME WEB "
        "CALC";
  else if (eq(q, "ID") || eq(q, "WHOAMI"))
    s = "UID=0 ROOT / YENOS ONLY";
  else if (eq(q, "LS"))
    s = "01.TXT  02.TXT  MAIN.YSH";
  else if (eq(q, "UP"))
    s = num(now() / 100);
  else if (eq(q, "MEM"))
    s = num(used);
  else if (eq(q, "SYS"))
    s = "YENOS 0.5 / X86 32 BIT";
  else if (eq(q, "CLEAR"))
    s = "";
  else if (prefix(q, "ECHO "))
    s = q + 5;
  else if (eq(q, "SAVE")) {
    saveNotes();
    s = "SEE NOTES FOR STATUS";
  } else if (eq(q, "EDIT")) {
    editScript();
    s = "MAIN.YSH";
  } else if (eq(q, "RUN")) {
    q[0] = 0;
    editScript();
    runText();
    return;
  } else if (eq(q, "REMOVE")) {
    if (!pkg[0])
      s = "NO PACKAGE";
    else {
      Block b;
      fill((B *)&b, 512, 0);
      if (sector(5, &b, 1)) {
        closeId(USERAPP);
        pkg[0] = 0;
        s = "REMOVED";
      } else
        s = "DISK ERROR";
    }
  } else if (prefix(q, "KILL ")) {
    s = "NO SUCH TAB";
    for (int i = 0; i < count; i++)
      if (eq(q + 5, names[tabs[i]])) {
        int id = tabs[i];
        closeTab(i);
        if (id == SHELL)
          return;
        s = "CLOSED";
        break;
      }
  } else {
    int dest = -1;
    if (eq(q, "NOTE"))
      dest = NOTES;
    if (eq(q, "TIME"))
      dest = CLOCK;
    for (int i = 0; i <= USERAPP; i++)
      if (*q && eq(q, names[i]))
        dest = i;
    if (dest >= 0) {
      openapp(dest);
      s = "OK";
    }
  }
  // A close above may have compacted the state pool.
  t = state(SHELL);
  t->reply[0] = 0;
  append(t->reply, s);
  t->line[0] = 0;
}
