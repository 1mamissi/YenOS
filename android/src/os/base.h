typedef unsigned int U;
typedef unsigned short H;
typedef unsigned char B;
#define W 432
#define HEIGHT 864
#define SIZE (W * HEIGHT)
static inline void out(int p, B v) {
  asm volatile("outb %0,%1" ::"a"(v), "Nd"((H)p));
}
static inline B in(int p) {
  B v;
  asm volatile("inb %1,%0" : "=a"(v) : "Nd"((H)p));
  return v;
}
static inline U inl(int p) {
  U v;
  asm volatile("inl %1,%0" : "=a"(v) : "Nd"((H)p));
  return v;
}
static inline void outl(int p, U v) {
  asm volatile("outl %0,%1" ::"a"(v), "Nd"((H)p));
}
static inline void ow(int p, H v) {
  asm volatile("outw %0,%1" ::"a"(v), "Nd"((H)p));
}
static inline H iw(int p) {
  H v;
  asm volatile("inw %1,%0" : "=a"(v) : "Nd"((H)p));
  return v;
}
static void fill(B *p, int n, B v) {
  if (n > 0)
    asm volatile("rep stosb" : "+D"(p), "+c"(n) : "a"(v) : "memory");
}
static void copy(B *d, const B *s, int n) {
  asm volatile("rep movsb" : "+D"(d), "+S"(s), "+c"(n)::"memory");
}
static int min(int a, int b) { return a < b ? a : b; }
static int max(int a, int b) { return a > b ? a : b; }
static int abs(int a) { return a < 0 ? -a : a; }
static int len(const char *p) {
  int n = 0;
  while (p[n])
    n++;
  return n;
}
static int eq(const char *a, const char *b) {
  while (*a && *a == *b) {
    a++;
    b++;
  }
  return *a == *b;
}
static char *num(int n) {
  static char t[14];
  int i = 13;
  U a = n < 0 ? 0u - (U)n : (U)n;
  do {
    t[--i] = '0' + a % 10;
    a /= 10;
  } while (a);
  if (n < 0)
    t[--i] = '-';
  return t + i;
}
static void two(char *p, int v) {
  p[0] = '0' + (v / 10) % 10;
  p[1] = '0' + v % 10;
}
static B *fb;
static U pci(U a) {
  outl(0xcf8, a | 0x80000000);
  return inl(0xcfc);
}
static void reg(int i, int v) {
  ow(0x1ce, i);
  ow(0x1cf, v);
}
static int touch;
static void video(void) {
  touch = inl(0x5d0) == 0x59454e32;
  fb = (B *)0xe0000000;
  for (U i = 0; i < 65536; i += 2048)
    if (pci(i + 8) >> 24 == 3) {
      U a = pci(i + 16) & ~15u;
      if (a >= 0x10000000)
        fb = (B *)a;
      break;
    }
  reg(4, 0);
  reg(1, W);
  reg(2, HEIGHT);
  reg(3, 8);
  reg(4, 0x41);
}
static int rtc(int k) {
  out(0x70, k);
  int v = in(0x71);
  return (v >> 4) * 10 + (v & 15);
}
static volatile U ticks;
static H idt[33][4];
asm(".global clock_tick\nclock_tick: push %eax; incl ticks; mov $32,%al; out "
    "%al,$32; pop %eax; iret");
extern void clock_tick(void);
static void timer(void) {
  U a = (U)clock_tick;
  idt[32][0] = a;
  idt[32][1] = 8;
  idt[32][2] = 0x8e00;
  idt[32][3] = a >> 16;
  struct __attribute__((packed)) {
    H size;
    U base;
  } ptr = {sizeof(idt) - 1, (U)idt};
  asm volatile("lidt %0" ::"m"(ptr));
  out(0x20, 17);
  out(0xa0, 17);
  out(0x21, 32);
  out(0xa1, 40);
  out(0x21, 4);
  out(0xa1, 2);
  out(0x21, 1);
  out(0xa1, 1);
  out(0x21, 254);
  out(0xa1, 255);
  out(0x43, 0x36);
  out(0x40, 11932 & 255);
  out(0x40, 11932 >> 8);
  asm volatile("sti");
}
static U now(void) { return touch ? inl(0x5d8) : ticks; }
static int ready(int data) {
  for (int n = 0; n < 300000; n++) {
    B s = in(0x1f7);
    if (s & 128)
      continue;
    if (!s || (s & 33))
      return 0;
    if (!data || (s & 8))
      return 1;
  }
  return 0;
}
typedef union {
  H words[256];
  char bytes[512];
} Block;
static int mounted;
static int sector(int k, Block *buf, int write) {
  if (k < 0 || k > 5 || (write && (!k || !mounted)))
    return 0;
  out(0x1f6, 0xe0);
  for (int i = 0; i < 4; i++)
    in(0x3f6);
  if (!ready(0))
    return 0;
  out(0x1f2, 1);
  out(0x1f3, k);
  out(0x1f4, 8);
  out(0x1f5, 0);
  out(0x1f7, write ? 0x30 : 0x20);
  if (!ready(1))
    return 0;
  for (int i = 0; i < 256; i++)
    if (write)
      ow(0x1f0, buf->words[i]);
    else
      buf->words[i] = iw(0x1f0);
  if (write) {
    if (!ready(0))
      return 0;
    out(0x1f7, 0xe7);
  }
  return ready(0);
}
static int theme, english, nativeType;
static void mount(void) {
  Block b;
  if (!sector(0, &b, 0))
    return;
  b.bytes[8] = 0;
  if (!eq(b.bytes, "YEN02FS!"))
    return;
  mounted = sector(4, &b, 0);
  theme = mounted && b.bytes[0] == 1;
  english = mounted && b.bytes[1] == 1;
}
static int settheme(int k) {
  Block b;
  fill((B *)&b, 512, 0);
  b.bytes[0] = theme = k;
  b.bytes[1] = english;
  return sector(4, &b, 1);
}
static void waitbus(void) {
  for (int i = 0; i < 30000 && (in(0x64) & 2); i++)
    ;
}
static int readbus(void) {
  for (int i = 0; i < 30000; i++)
    if (in(0x64) & 1)
      return in(0x60);
  return -1;
}
static void inputinit(void) {
  if (touch)
    return;
  waitbus();
  out(0x64, 0xa8);
  waitbus();
  out(0x64, 0x20);
  int cfg = readbus();
  waitbus();
  out(0x64, 0x60);
  waitbus();
  out(0x60, (cfg | 64) & ~51);
  waitbus();
  out(0x64, 0xd4);
  waitbus();
  out(0x60, 0xf4);
  readbus();
}
