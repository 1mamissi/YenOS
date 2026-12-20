// Android NDK bitmap ABI. The only writable surface is our own 432x864
// RGB565 Bitmap. No direct buffers or storage handles enter guest code.
#include "machine.c"
typedef struct {
  U width, height, stride, format, flags;
} Info;
extern int AndroidBitmap_getInfo(void *, void *, Info *);
extern int AndroidBitmap_lockPixels(void *, void *, void **);
extern int AndroidBitmap_unlockPixels(void *, void *);
#define JNI(name)                                                              \
  __attribute__((visibility("default"))) Java_studio_sid_yen_Main_##name
void JNI(reset)(void *env, void *klass) {
  for (U i = 0; i < sizeof(ram); i++)
    ram[i] = 0;
  for (U i = 0; i < DISK; i++)
    disk[i] = 0;
  for (U i = 0; i < sizeof(incoming); i++)
    incoming[i] = 0;
  for (U i = 0; i < 256; i++)
    colors[i] = 0;
  for (U i = 0; i < 8; i++)
    r[i] = 0;
  typesReady = 0;
  ip = mode = pe = table = rtcReg = ptr = block = dac = red = green = event =
      timeCs = day = hm = seek = 0;
  cf = zf = sf = of = fault = state = flash = delay = browser = 0;
}
int JNI(frame)(void *env, void *klass, void *bmp, U e, U tick, U date,
               U clock) {
  Info info;
  if (AndroidBitmap_getInfo(env, bmp, &info) || info.width != 432 ||
      info.height != 864 || info.stride != 864 || info.format != 4)
    return -2;
  void *page = 0;
  if (AndroidBitmap_lockPixels(env, bmp, &page))
    return -3;
  pixels = page;
  int v = advance(e, tick, date, clock);
  pixels = 0;
  if (AndroidBitmap_unlockPixels(env, bmp))
    return -4;
  return v;
}
int JNI(word)(void *env, void *klass, U n, U write, U value) {
  if (n >= 640)
    return 0;
  B *p = saved() + n * 4;
  U v = 0;
  for (U i = 0; i < 4; i++) {
    if (write)
      p[i] = value >> (i * 8);
    v |= (U)p[i] << (8 * i);
  }
  return (int)v;
}
void JNI(letter)(void *env, void *klass, U pos, U value) {
  if (pos < sizeof(incoming))
    inbox()[pos] = value;
}

int JNI(scalar)(void *env, void *klass, U index) { return scalar(index); }
void JNI(glyphRow)(void *env, void *klass, U index, U row, U first, U last) {
  if (index >= HAN_COUNT || row >= 24)
    return;
  B *dst = shapes[index] + row * 6;
  for (int j = 0; j < 3; j++) {
    dst[j] = first >> (j * 8);
    dst[j + 3] = last >> (j * 8);
  }
  if (index == HAN_COUNT - 1 && row == 23)
    enableFont();
}
