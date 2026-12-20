// A purpose-built, closed-image PC for YenOS. No guest-supplied binaries.
// Implements only the 16/32 bit instruction and device subset in our image.
// The serial device is an event latch, never a command channel to the host.
typedef unsigned int U;
typedef unsigned short H;
typedef unsigned char B;
typedef signed char S;
#include "image.h"
enum {
  BASE = 0x7000,
  END = 0x20000,
  VGA = 0xe0000000u,
  PIXELS = 432 * 864,
  DISK = 6 * 512
};
#ifdef ANDROID
typedef H Pixel;
static Pixel *pixels;
#else
typedef U Pixel;
static Pixel pixels[PIXELS];
B *screen(void) { return (B *)pixels; }
#endif
static Pixel colors[256];
#include "typefaces.h"
static B ram[END - BASE], disk[DISK], incoming[441];
B *saved(void) { return disk + 512; }
B *inbox(void) { return incoming; }
enum { A, C, D, BX, SP, BP, SI, DI };
static U r[8], ip, mode, pe, table, rtcReg, ptr, block, dac, red, green, event,
    timeCs, day, hm, seek;
static U cf, zf, sf, of, fault, state, flash, delay, browser;
static inline U mask(U w) { return ~0u >> (32 - 8 * w); }
static inline U extend(U x, U w) {
  return w == 1 ? (U)(S)x : w == 2 ? (U)(short)x : x;
}
static inline int valid(U p, U n) {
  return p >= BASE && p <= END && n <= END - p;
}
static U readm(U p, U w) {
  const B *m;
  if (p >= 0xffff0000u)
    p = 0xf0000 + (p & 0xffff);
  if (p >= 0xf0000 && p <= 0x100000 - w)
    m = image + (p - 0xf0000);
  else if (valid(p, w))
    m = ram + (p - BASE);
  else {
    fault = 1;
    return 0;
  }
  U v = m[0];
  if (w >= 2)
    v |= (U)m[1] << 8;
  if (w == 4)
    v |= (U)m[2] << 16 | (U)m[3] << 24;
  return v;
}
static void writem(U p, U w, U x) {
  if (!valid(p, w)) {
    fault = 1;
    return;
  }
  B *m = &ram[p - BASE];
  m[0] = x;
  if (w >= 2)
    m[1] = x >> 8;
  if (w == 4) {
    m[2] = x >> 16;
    m[3] = x >> 24;
  }
}
static inline U fetch(U w) {
  U x = readm(ip, w);
  ip += w;
  return x;
}
static inline U next(void) { return fetch(1); }
static inline U get(U p, U w) {
  if (p >= 8)
    return readm(p, w);
  return w == 1 && p >= 4 ? (r[p - 4] >> 8) & 255 : r[p] & mask(w);
}
static inline void put(U p, U w, U x) {
  if (p >= 8)
    writem(p, w, x);
  else if (w == 1 && p >= 4)
    r[p - 4] = (r[p - 4] & ~0xff00) | ((x & 255) << 8);
  else
    r[p] = (r[p] & ~mask(w)) | (x & mask(w));
}
static inline void push(U a) {
  r[SP] -= 4;
  writem(r[SP], 4, a);
}
static inline U pop(void) {
  U x = readm(r[SP], 4);
  r[SP] += 4;
  return x;
}
// Registers are represented by the reserved addresses 0..7.
static U operand(U b) {
  U mod = b >> 6, j = b & 7, addr = 0;
  if (mod == 3)
    return j;
  if (!mode) {
    if (!mod && j == 6)
      return fetch(2);
    fault = 1;
    return 0;
  }
  if (j == 4) {
    U s = next(), i = (s >> 3) & 7;
    j = s & 7;
    if (i != SP)
      addr += r[i] << (s >> 6);
  }
  if (!mod && j == BP)
    addr += fetch(4);
  else
    addr += r[j];
  if (mod == 1)
    addr += (S)next();
  if (mod == 2)
    addr += fetch(4);
  return addr;
}
static int test(U n) {
  switch (n & 15) {
  case 0:
    return of;
  case 1:
    return !of;
  case 2:
    return cf;
  case 3:
    return !cf;
  case 4:
    return zf;
  case 5:
    return !zf;
  case 6:
    return cf || zf;
  case 7:
    return !cf && !zf;
  case 8:
    return sf;
  case 9:
    return !sf;
  case 12:
    return sf != of;
  case 13:
    return sf == of;
  case 14:
    return zf || sf != of;
  case 15:
    return !zf && sf == of;
  default:
    fault = 2;
    return 0;
  }
}
static U flags(U x, U w) {
  x &= mask(w);
  sf = x >> (w * 8 - 1);
  zf = x == 0;
  return x;
}
static U alu(U op, U a, U b, U w) {
  U carry = cf, x, hi = 1u << (8 * w - 1);
  cf = of = 0;
  b &= mask(w);
  switch (op) {
  case 0:
  case 2:
    x = (a + b + (op == 2 ? carry : 0)) & mask(w);
    cf = x < a || (op == 2 && carry && x == a);
    of = !!(~(a ^ b) & (a ^ x) & hi);
    break;
  case 1:
    x = a | b;
    break;
  case 4:
    x = a & b;
    break;
  case 6:
    x = a ^ b;
    break;
  default:
    x = a - b - (op == 3 ? carry : 0);
    cf = a < b || (op == 3 && carry && a == b);
    of = !!((a ^ b) & (a ^ x) & hi);
  }
  return flags(x, w);
}
static void incdec(U p, U w, U down) {
  U keep = cf;
  U x = alu(down ? 5 : 0, get(p, w), 1, w);
  put(p, w, x);
  cf = keep;
}
static U input(U port) {
  U v = 0;
  switch (port) {
  case 0x5e4:
    return typesReady;
  case 0x5d0:
    return 0x59454e32;
  case 0x5d4:
    v = event;
    event = 0;
    return v;
  case 0x5d8:
    return timeCs;
  case 0x5dc:
    return seek < sizeof(incoming) ? incoming[seek++] : 0;
  case 0xcfc:
    return ~0u;
  case 0x1f7:
    return 0x48;
  case 0x1f0:
    if (ptr + 1 < DISK) {
      v = disk[ptr] | disk[ptr + 1] << 8;
      ptr += 2;
    }
    return v;
  case 0x71:
    switch (rtcReg) {
    case 2:
      v = hm % 100;
      break;
    case 4:
      v = hm / 100;
      break;
    case 7:
      v = day % 100;
      break;
    case 8:
      v = day / 100 % 100;
      break;
    case 9:
      v = day / 10000 % 100;
      break;
    }
    return v / 10 * 16 + v % 10;
  default:
    return 0;
  }
}
static void output(U port, U v) {
  switch (port) {
  case 0x5d4:
    state |= 1;
    break;
  case 0x5d8:
    delay = v;
    break;
  case 0x5dc:
    browser = v;
    break;
  case 0x5e4:
    paintCharacter(v);
    break;
  case 0x5e0:
    state |= 16;
    break;
  case 0x70:
    rtcReg = v;
    break;
  case 0x1f3:
    block = v;
    break;
  case 0x1f7:
    if (v == 0xe7)
      flash = 1;
    else
      ptr = block * 512;
    break;
  case 0x1f0:
    if (ptr >= 512 && ptr + 1 < DISK) {
      disk[ptr] = v;
      disk[ptr + 1] = v >> 8;
      ptr += 2;
    }
    break;
  case 0x3c8:
    dac = 3 * v;
    break;
  case 0x3c9:
    if (dac >= 768)
      break;
    if (dac % 3 == 0)
      red = v;
    else if (dac % 3 == 1)
      green = v;
    else {
#ifdef ANDROID
      colors[dac / 3] = (red >> 1) << 11 | green << 5 | (v >> 1);
#else
      colors[dac / 3] = 0xff000000 | (v * 255 / 63) << 16 |
                        (green * 255 / 63) << 8 | (red * 255 / 63);
#endif
    }
    dac++;
    break;
  }
}
// In touch mode the guest only writes full spans. Translate indices directly
// into the backing bitmap, with no intermediate indexed framebuffer.
static void repeat(U op, U w) {
  U dest = r[DI], src = r[SI], size = (op & 1) ? w : 1;
  if (r[C] > PIXELS) {
    fault = 1;
    return;
  }
  U n = r[C] * size;
  if (op == 0xaa && dest >= VGA && dest - VGA <= PIXELS &&
      n <= PIXELS - (dest - VGA)) {
    Pixel c = colors[r[A] & 255];
    Pixel *p = pixels + (dest - VGA);
    for (U i = 0; i < n; i++)
      p[i] = c;
  } else if (!valid(dest, n))
    fault = 1;
  else if (op == 0xab) {
    for (U i = 0; i < n; i += size)
      writem(dest + i, size, r[A]);
  }
  else if (op == 0xaa) {
    for (U i = 0; i < n; i++)
      ram[dest - BASE + i] = r[A];
  } else if (op == 0xa4 && src >= 0xf0000 && src <= 0x100000 &&
             n <= 0x100000 - src) {
    for (U i = 0; i < n; i++)
      ram[dest - BASE + i] = image[src - 0xf0000 + i];
    r[SI] += n;
  } else if ((op == 0xa4 || op == 0xa5) && valid(src, n)) {
    for (U i = 0; i < n; i++)
      ram[dest - BASE + i] = ram[src - BASE + i];
    r[SI] += n;
  } else
    fault = 4;
  r[DI] += n;
  r[C] = 0;
}
static U packflags(void) {
  return cf | (zf << 6) | (sf << 7) | (of << 11) | 0x202;
}
static void unpack(U f) {
  cf = f & 1;
  zf = (f >> 6) & 1;
  sf = (f >> 7) & 1;
  of = (f >> 11) & 1;
}
static U execute(void) {
  U at = ip;
  for (U fuel = 16000000; fuel && !fault; fuel--) {
    at = ip;
    U op = next(), w = mode ? 4 : 2;
    if (op == 0x66) {
      w = 6 - w;
      op = next();
    }
    U b, g, p, x, y, z;
    if (op < 0x40 && (op & 7) < 6) {
      U kind = op >> 3;
      if (!(op & 1))
        w = 1;
      if (op & 4) {
        p = A;
        y = fetch(w);
      } else {
        b = next();
        p = operand(b);
        g = (b >> 3) & 7;
        if (op & 2) {
          x = p;
          p = g;
          g = x;
        }
        y = get(g, w);
      }
      x = alu(kind, get(p, w), y, w);
      if (kind != 7)
        put(p, w, x);
    } else if (op >= 0x40 && op <= 0x4f)
      incdec(op & 7, w, op & 8);
    else if (op >= 0x50 && op <= 0x57)
      push(r[op & 7]);
    else if (op >= 0x58 && op <= 0x5f) {
      x = pop();
      r[op & 7] = x;
    } else if ((op & 0xf0) == 0x70) {
      x = (S)next();
      if (test(op))
        ip += x;
    } else if ((op & 0xf0) == 0xb0) {
      if (op < 0xb8)
        w = 1;
      put(op & 7, w, fetch(w));
    } else
      switch (op) {
      case 0x0f:
        op = next();
        if (op >= 0x80 && op < 0x90) {
          x = fetch(w);
          if (test(op))
            ip += x;
          break;
        }
        b = next();
        p = operand(b);
        g = (b >> 3) & 7;
        if (op == 1) {
          if (g == 3)
            table = readm(p + 2, 4);
          else if (g != 2)
            fault = 5;
        } else if (op == 0x20)
          r[p & 7] = pe;
        else if (op == 0x22)
          pe = r[p & 7] & 1;
        else if (op >= 0x90 && op < 0xa0)
          put(p, 1, test(op));
        else if (op == 0xa3 && p < 8)
          cf = (r[p] >> (r[g] & 31)) & 1;
        else if (op == 0xaf)
          r[g] *= get(p, w);
        else if (op == 0xb6 || op == 0xb7 || op == 0xbe || op == 0xbf) {
          x = 1 + (op & 1);
          y = get(p, x);
          put(g, w, op & 8 ? extend(y, x) : y);
        } else
          fault = 5;
        break;
      case 0x68:
        push(fetch(w));
        break;
      case 0x6a:
        push((S)next());
        break;
      case 0x69:
      case 0x6b:
        b = next();
        p = operand(b);
        x = op == 0x69 ? fetch(w) : (U)(S)next();
        put((b >> 3) & 7, w, get(p, w) * x);
        break;
      case 0x80:
      case 0x81:
      case 0x83:
        if (op == 0x80)
          w = 1;
        b = next();
        p = operand(b);
        g = (b >> 3) & 7;
        y = op == 0x83 ? (U)(S)next() : fetch(w);
        x = alu(g, get(p, w), y, w);
        if (g != 7)
          put(p, w, x);
        break;
      case 0x84:
      case 0x85:
        if (!(op & 1))
          w = 1;
        b = next();
        p = operand(b);
        alu(4, get(p, w), get((b >> 3) & 7, w), w);
        break;
      case 0x88:
      case 0x89:
      case 0x8a:
      case 0x8b:
      case 0x8d:
      case 0x8e:
        b = next();
        p = operand(b);
        g = (b >> 3) & 7;
        if (op == 0x8e)
          break;
        if (op == 0x8d) {
          r[g] = p;
          break;
        }
        if (!(op & 1))
          w = 1;
        if (op & 2)
          put(g, w, get(p, w));
        else
          put(p, w, get(g, w));
        break;
      case 0x90:
        break;
      case 0x99:
        r[D] = 0u - (r[A] >> 31);
        break;
      case 0xa0:
      case 0xa1:
      case 0xa2:
      case 0xa3:
        p = fetch(mode ? 4 : 2);
        if (!(op & 1))
          w = 1;
        if (op & 2)
          put(p, w, get(A, w));
        else
          put(A, w, get(p, w));
        break;
      case 0xa8:
      case 0xa9:
        if (op == 0xa8)
          w = 1;
        alu(4, get(A, w), fetch(w), w);
        break;
      case 0xc1:
      case 0xd1:
      case 0xd3:
        b = next();
        p = operand(b);
        g = (b >> 3) & 7;
        x = get(p, w);
        y = (op == 0xc1 ? next() : op == 0xd1 ? 1 : r[C]) & 31;
        if (!y)
          break;
        if (g == 4) {
          cf = x >> (32 - y) & 1;
          z = x << y;
          of = cf ^ (z >> 31);
        } else if (g == 5 || g == 7) {
          cf = x >> (y - 1) & 1;
          z = g == 5 ? x >> y : (U)((int)x >> y);
          of = g == 5 ? x >> 31 : 0;
        } else {
          fault = 6;
          break;
        }
        put(p, w, flags(z, w));
        break;
      case 0xc3:
        ip = pop();
        break;
      case 0xc6:
      case 0xc7:
        if (op == 0xc6)
          w = 1;
        p = operand(next());
        put(p, w, fetch(w));
        break;
      case 0xc9:
        r[SP] = r[BP];
        r[BP] = pop();
        break;
      case 0xcf:
        ip = pop();
        pop();
        unpack(pop());
        break;
      case 0xe4:
      case 0xe5:
      case 0xe6:
      case 0xe7:
      case 0xec:
      case 0xed:
      case 0xee:
      case 0xef:
        if (!(op & 1))
          w = 1;
        p = op & 8 ? (r[D] & 65535) : next();
        if (op & 2)
          output(p, get(A, w));
        else
          put(A, w, input(p));
        break;
      case 0xe8:
      case 0xe9:
      case 0xeb:
        x = op == 0xeb ? (U)(S)next() : fetch(w);
        if (op == 0xe8)
          push(ip);
        ip += x;
        break;
      case 0xea:
        x = fetch(w);
        y = fetch(2);
        mode = pe; // CS picks up its default width only on a far jump.
        ip = mode ? x : x + (y << 4);
        break;
      case 0xf3:
        repeat(next(), w);
        break;
      case 0xf4:
        return 0;
      case 0xf6:
      case 0xf7:
        if (op == 0xf6)
          w = 1;
        b = next();
        p = operand(b);
        g = (b >> 3) & 7;
        x = get(p, w);
        if (!g)
          alu(4, x, fetch(w), w);
        else if (g == 2)
          put(p, w, ~x);
        else if (g == 3)
          put(p, w, alu(5, 0, x, w));
        else if (g == 6 && x && !r[D]) {
          r[D] = r[A] % x;
          r[A] /= x;
        } else if (g == 7 && x && r[D] == 0u - (r[A] >> 31) &&
                   !(x == ~0u && r[A] == 0x80000000)) {
          r[D] = (int)r[A] % (int)x;
          r[A] = (int)r[A] / (int)x;
        } else
          fault = 7;
        break;
      case 0xfa:
      case 0xfb:
      case 0xfc:
        break;
      case 0xff:
        b = next();
        p = operand(b);
        g = (b >> 3) & 7;
        x = get(p, w);
        if (g < 2)
          incdec(p, w, g);
        else if (g == 2) {
          push(ip);
          ip = x;
        } else if (g == 4)
          ip = x;
        else if (g == 6)
          push(x);
        else
          fault = 8;
        break;
      default:
        fault = 9;
      }
  }
  return at | ((fault ? fault : 10) << 20);
}
// The host wakes a halted CPU on demand through its own IRQ0 gate.
// On success bits are paint, flush, clock speed, picker, web active and open.
int advance(U ev, U centis, U date, U clock) {
  state = flash = seek = 0;
  event = ev;
  timeCs = centis;
  day = date;
  hm = clock;
  if (!ip) {
    for (U i = 0; i < 8; i++)
      disk[i] = "YEN02FS!"[i];
    ip = 0xfffffff0u;
  } else {
    U gate = table + 32 * 8;
    push(packflags());
    push(8);
    push(ip);
    ip = readm(gate, 2) | (readm(gate + 6, 2) << 16);
  }
  U error = execute();
  return error ? -(int)error
               : (int)(state | flash * 2 | delay * 4 | browser * 32);
}
#ifdef TESTING
U peek(U p) { return readm(p, 4); }
B *peekmem(void) { return ram; }
#endif
