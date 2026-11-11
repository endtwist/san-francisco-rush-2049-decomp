#!/usr/bin/env python3
"""raw2png.py RAW PNG — m64cov 'shot' (640x480 RGB, bottom-up) -> PNG (stdlib only)."""
import struct, sys, zlib
d = open(sys.argv[1], 'rb').read(); w, h = 640, 480
rows = b''.join(b'\x00' + d[(h - 1 - y) * w * 3:(h - y) * w * 3] for y in range(h))
def ch(t, x): return struct.pack('>I', len(x)) + t + x + struct.pack('>I', zlib.crc32(t + x) & 0xffffffff)
open(sys.argv[2], 'wb').write(b'\x89PNG\r\n\x1a\n' + ch(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 2, 0, 0, 0)) + ch(b'IDAT', zlib.compress(rows)) + ch(b'IEND', b''))
