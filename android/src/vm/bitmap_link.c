// Link-only import declarations. libjnigraphics.so is provided by Android.
// Do NOT ship this object. The export table is used only to resolve ELF names.
__asm__(".global AndroidBitmap_getInfo, AndroidBitmap_lockPixels, "
        "AndroidBitmap_unlockPixels\n"
        "AndroidBitmap_getInfo: .word 0\nAndroidBitmap_lockPixels: .word "
        "0\nAndroidBitmap_unlockPixels: .word 0");
