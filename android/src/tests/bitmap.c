// Exercise the same native Android entry points on a build host with a
// stand-in bitmap, including bounds, cold restart, and the persisted store.
#define ANDROID 1
#include "../vm/android.c"
static unsigned short rgb[PIXELS + 2];
int AndroidBitmap_getInfo(void *env, void *bmp, Info *info) {
  *info = (Info){432, 864, 864, 4, 0};
  return 0;
}
int AndroidBitmap_lockPixels(void *env, void *bmp, void **page) {
  *page = rgb + 1;
  return 0;
}
int AndroidBitmap_unlockPixels(void *env, void *bmp) { return 0; }
#define op(EVENT)                                                              \
  Java_studio_sid_yen_Main_frame(0, 0, 0, EVENT, 4200, 261220, 1453)
#define check(T)                                                               \
  do {                                                                         \
    if (!(T))                                                                  \
      return __LINE__;                                                         \
  } while (0)
int main(void) {
  rgb[0] = rgb[PIXELS + 1] = 0x1973;
  Java_studio_sid_yen_Main_reset(0, 0);
  check(op(0) == 1);
  check(rgb[1] != 0 && rgb[PIXELS] != 0);
  check(op(131) == 1 && op('A') == 1 && (op(130) & 2));
  U copy[640];
  for (int i = 0; i < 640; i++)
    copy[i] = Java_studio_sid_yen_Main_word(0, 0, i, 0, 0);
  check(copy[0] == 'A');
  Java_studio_sid_yen_Main_reset(0, 0);
  for (int i = 0; i < 640; i++)
    Java_studio_sid_yen_Main_word(0, 0, i, 1, copy[i]);
  check(op(0) == 1 && op(131) == 1 && op('B') == 1 && (op(130) & 2));
  check(Java_studio_sid_yen_Main_word(0, 0, 0, 0, 0) == 0x4241);
  check((op(139) & 96) == 96 && (op(138) & 96) == 64 && (op(138) & 96) == 96);
  check((op(137) & 96) == 0);
  check(rgb[0] == 0x1973 && rgb[PIXELS + 1] == 0x1973);
  return 0;
}
