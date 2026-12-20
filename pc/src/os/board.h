// Hardware configuration for an i440FX/PIIX3 board after a cold reset.
// Assign only the devices used on this board. No PCI BIOS or option ROM.
static void trace(const char *s) {
  while (*s)
    out(0xe9, *s++);
  out(0xe9, 10);
}
static void setpci(U index, U value) {
  outl(0xcf8, 0x80000000 | index);
  outl(0xcfc, value);
}
static void enablepci(U base, H bits) {
  outl(0xcf8, 0x80000000 | base | 4);
  ow(0xcfc, bits);
}
static volatile B *displayLink;
static void board(void) {
  trace("YenOS / RESET / PM32");
  for (U slot = 0; slot < 65536; slot += 2048) {
    U device = pci(slot);
    if (device == 0xffffffff)
      continue;
    if ((pci(slot + 8) >> 24) == 3) {
      setpci(slot + 0x10, 0xe0000000);
      setpci(slot + 0x18, 0xe1000000);
      enablepci(slot, 3);
      trace("PCI / VGA");
    }
    if (device == 0x11101af4) {
      setpci(slot + 0x10, 0xe2000000);
      setpci(slot + 0x18, 0xe2100000);
      setpci(slot + 0x1c, 0);
      enablepci(slot, 2);
      if ((pci(slot + 0x18) & 0xfffffff0) == 0xe2100000) {
        displayLink = (volatile B *)0xe2100000;
        trace("PCI / AUX");
      }
    }
    for (U fn = 0; fn < 2048; fn += 256) {
      U a = slot + fn;
      if (pci(a) == 0x70108086) {
        setpci(a + 0x40, pci(a + 0x40) | 0x8000);
        enablepci(a, 1);
        trace("PCI / IDE");
      }
    }
  }
  in(0x3da);
  out(0x3c0, 0x20);
  out(0x3c6, 0xff);
}
