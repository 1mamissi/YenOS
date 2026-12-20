static int number(char *s, int *n) {
  int x = 0, neg = *s == '-';
  if (neg)
    s++;
  if (!*s)
    return 0;
  while (*s) {
    if (*s < '0' || *s > '9' || x >= 10000)
      return 0;
    x = x * 10 + *s++ - '0';
  }
  *n = neg ? -x : x;
  return 1;
}
// A section is a single button event. The only persistent variable is local
// to that tab. All arithmetic is checked and numbers stay within eight digits.
static void script(char *src, int button, int *val, char *reply) {
  int section = 0, depth = 0, left[4], steps = STEPS;
  char *start[4];
  reply[0] = 0;
  char line[82];
  while (*src) {
    if (--steps < 0)
      YERR("STEP LIMIT");
    int n = 0;
    while (*src && *src != 10) {
      if (n == 81) {
        YERR("LINE TOO LONG");
      }
      line[n++] = *src++;
    }
    if (*src)
      src++;
    line[n] = 0;
    if (depth && line[0] == 58)
      YERR("MISSING END");
    if (eq(line, ":A")) {
      section = 1;
      continue;
    }
    if (eq(line, ":B")) {
      section = 2;
      continue;
    }
    if (section != button || !n || line[0] == '#')
      continue;
    if (prefix(line, "REPEAT ")) {
      int reps;
      if (depth == 4 || !number(line + 7, &reps) || reps < 1)
        YERR("BAD REPEAT");
      start[depth] = src;
      left[depth++] = reps;
    } else if (eq(line, "END")) {
      if (!depth)
        YERR("UNEXPECTED END");
      if (--left[depth - 1])
        src = start[depth - 1];
      else
        depth--;
    } else if (prefix(line, "AI ")) {
      steps -= 32;
      if (steps < 0)
        YERR("STEP LIMIT");
      append(reply, suggest(line + 3));
    } else if (prefix(line, "ECHO "))
      append(reply, line + 5);
    else if (eq(line, "SHOW"))
      append(reply, num(*val));
#ifdef YEN_GUEST
    else if (eq(line, "MEM"))
      append(reply, num(used));
    else if (eq(line, "UP"))
      append(reply, num(now() / 100));
#endif
    else if (eq(line, "SYS"))
      append(reply, "YENOS 0.5");
    else if (eq(line, "TIME")) {
      char t[] = "00:00";
      two(t, rtc(4));
      two(t + 3, rtc(2));
      append(reply, t);
    } else if (prefix(line, "SET ") || prefix(line, "ADD ") ||
               prefix(line, "MUL ")) {
      int v;
      if (!number(line + 4, &v)) {
        YERR("BAD NUMBER");
      }
      if (line[0] == 'S')
        *val = v;
      else if (line[0] == 'A')
        *val += v;
      else if (v && abs(*val) > 99999999 / abs(v)) {
        YERR("OVERFLOW");
      } else
        *val *= v;
      if (abs(*val) > 99999999) {
        *val = 0;
        YERR("OVERFLOW");
      }
    } else {
      YERR("UNKNOWN INSTRUCTION");
    }
  }
  if (depth)
    YERR("MISSING END");
  if (!reply[0])
    append(reply, "OK");
}
