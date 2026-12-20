// Portable YSH runner. Text files are data only. No subprocesses.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
static int eq(const char *a, const char *b) { return !strcmp(a, b); }
static int prefix(const char *a, const char *b) {
  return !strncmp(a, b, strlen(b));
}
static char *num(int n) {
  static char b[24];
  snprintf(b, sizeof(b), "%d", n);
  return b;
}
static int rtc(int k) {
  time_t t = time(NULL);
  struct tm *m = localtime(&t);
  return k == 4 ? m->tm_hour : m->tm_min;
}
static void two(char *s, int v) {
  s[0] = '0' + v / 10 % 10;
  s[1] = '0' + v % 10;
}
static int failed;
static void append(char *b, const char *s) {
  b[0] = 1;
  puts(s);
}
#define STEPS 1000000
#define YERR(msg)                                                              \
  do {                                                                         \
    failed = 1;                                                                \
    fprintf(stderr, "%s\n", msg);                                              \
    return;                                                                    \
  } while (0)
#include "../os/intent.h"
#include "../os/ysh.h"
static char *normalize(char *s) {
  char *d = s;
  for (char *p = s; *p; p++) {
    if (*p == '\r')
      continue;
    if (*p != '\n' && (*p < 32 || *p > 126))
      return NULL;
    *d++ = (*p >= 'a' && *p <= 'z') ? *p - 32 : *p;
  }
  *d = 0;
  return s;
}
int main(int argc, char **argv) {
  if (argc == 3 && !strcmp(argv[1], "ai")) {
    if (strlen(argv[2]) > 256 || !normalize(argv[2]))
      return 2;
    puts(suggest(argv[2]));
    return 0;
  }
  if (argc != 2) {
    fprintf(stderr, "yen file.ysh   |   yen ai \"check memory\"\n");
    return 2;
  }
  FILE *in = fopen(argv[1], "rb");
  if (!in) {
    perror("YSH");
    return 2;
  }
  size_t cap = 1024 * 1024;
  char *data = malloc(cap + 1);
  if (!data) {
    fclose(in);
    return 2;
  }
  size_t n = fread(data, 1, cap + 1, in);
  int bad = ferror(in) || n > cap || memchr(data, 0, n);
  fclose(in);
  if (!bad)
    data[n] = 0;
  if (bad || !normalize(data)) {
    free(data);
    fprintf(stderr, "Expected ASCII YSH up to 1 MiB\n");
    return 2;
  }
  int value = 0;
  char out[82];
  script(data, 0, &value, out);
  free(data);
  return failed;
}
