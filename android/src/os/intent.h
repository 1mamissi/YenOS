#include "model.h"
// Quantized centroid dot products. No command dispatch.
static const char *suggest(const char *s) {
  int score[sizeof(weights) / sizeof(weights[0])] = {0}, count = 0;
  while (*s) {
    while (*s == ' ')
      s++;
    const char *p = s;
    while (*s && *s != ' ')
      s++;
    int n = s - p;
    if (n == 0)
      break;
    if (n <= 6) {
      char tmp[7];
      for (int k = 0; k < n; k++)
        tmp[k] = p[k];
      tmp[n] = 0;
      if (eq(tmp, "MY") || eq(tmp, "THE") || eq(tmp, "I") || eq(tmp, "A") ||
          eq(tmp, "TO") || eq(tmp, "IS") || eq(tmp, "ON") || eq(tmp, "HOW") ||
          eq(tmp, "DO") || eq(tmp, "CAN") || eq(tmp, "PLEASE"))
        continue;
    }
    for (int i = 0; i < n; i++) {
      int a = i ? p[i - 1] : 32, b = p[i], c = i + 1 < n ? p[i + 1] : 32;
      int target = a * 65536 + b * 256 + c;
      int k = 0, end = sizeof(triples) / sizeof(int);
      while (k < end) {
        int half = (end + k) / 2;
        if (triples[half] < target)
          k = half + 1;
        else
          end = half;
      }
      count++;
      if (k == (int)(sizeof(triples) / sizeof(int)) || triples[k] != target)
        continue;
      for (unsigned int j = 0; j < sizeof(score) / sizeof(int); j++)
        score[j] += weights[j][k];
    }
  }
  int first = 0, second = 0, index = 0;
  for (unsigned int j = 0; j < sizeof(score) / sizeof(int); j++) {
    if (score[j] > first) {
      second = first;
      first = score[j];
      index = j;
    } else if (score[j] > second)
      second = score[j];
  }
  if (first < 65 || first < count * 9 || first - second < 24)
    return "UNSURE / TRY HELP";
  return suggestions[index];
}
