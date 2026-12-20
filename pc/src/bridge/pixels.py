"""Decode Chromium's own 8-bit RGB/RGBA screenshot, map to 216 VGA colours."""
import struct
import zlib

W, H = 432, 504
LEVEL = [(x * 5 + 127) // 255 for x in range(256)]
RED = bytes(16 + 36 * n for n in LEVEL)
GREEN = bytes(6 * n for n in LEVEL)
BLUE = bytes(LEVEL)


def pixels(blob):
    if blob[:8] != b'\x89PNG\r\n\x1a\n':
        raise ValueError("PNG signature")
    pos, chunks, bpp = 8, [], 0
    while pos + 12 <= len(blob):
        n, name = struct.unpack_from('>I4s', blob, pos)
        p = pos + 8
        pos += n + 12
        if pos > len(blob):
            raise ValueError("Truncated PNG")
        if name == b'IHDR':
            w, h, depth, mode, comp, f, interlace = struct.unpack_from('>2I5B', blob, p)
            if (w, h, depth, comp, f, interlace) != (W, H, 8, 0, 0, 0):
                raise ValueError("Unexpected screenshot format or dimensions")
            bpp = {2: 3, 6: 4}[mode]
        elif name == b'IDAT':
            chunks.append(blob[p:p+n])
        elif name == b'IEND':
            break
    stride = W * bpp
    length = (stride + 1) * H
    raw = zlib.decompressobj().decompress(b''.join(chunks), length + 1)
    if not bpp or len(raw) != length:
        raise ValueError("Unexpected PNG length")
    last = bytearray(stride)
    out = bytearray()
    for p in range(0, length, stride + 1):
        kind = raw[p]
        row = bytearray(raw[p+1:p+1+stride])
        if kind > 4:
            raise ValueError("PNG filter")
        if kind:
            for i in range(stride):
                a = row[i - bpp] if i >= bpp else 0
                b = last[i]
                if kind == 1:
                    pred = a
                elif kind == 2:
                    pred = b
                elif kind == 3:
                    pred = (a + b) >> 1
                else:
                    c = last[i-bpp] if i >= bpp else 0
                    da, db, dc = abs(b-c), abs(a-c), abs(a+b-2*c)
                    pred = a if da <= db and da <= dc else b if db <= dc else c
                row[i] = (row[i] + pred) & 255
        # Component sums never carry into adjacent bytes.
        rgb = sum(int.from_bytes(row[k::bpp].translate(t), 'little')
                  for k, t in enumerate((RED, GREEN, BLUE)))
        out.extend(rgb.to_bytes(W, 'little'))
        last = row
    return out
