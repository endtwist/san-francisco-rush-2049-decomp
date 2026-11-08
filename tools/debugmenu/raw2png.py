#!/usr/bin/env python3
"""mupen64plus READ_SCREEN raw (640x480 RGB, bottom-up) -> PNG. usage: raw2png.py in.raw out.png"""
import sys, struct, zlib
def raw2png(src, dst, w=640, h=480):
    d = open(src, 'rb').read()[:w*h*3]
    rows = []
    for y in range(h):
        sy = h - 1 - y
        rows.append(b'\x00' + d[sy*w*3:(sy+1)*w*3])
    def chunk(t, dd):
        c = t + dd
        return struct.pack('>I', len(dd)) + c + struct.pack('>I', zlib.crc32(c) & 0xffffffff)
    open(dst, 'wb').write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 2, 0, 0, 0)) +
                          chunk(b'IDAT', zlib.compress(b''.join(rows), 6)) + chunk(b'IEND', b''))
if __name__ == '__main__':
    raw2png(sys.argv[1], sys.argv[2])
