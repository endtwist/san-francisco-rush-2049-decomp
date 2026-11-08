"""Decoder for the Aug-2000 Dreamcast .LZS files.

It is the same LZSS as the N64 ROM's method 1 (tools/census/restable.py, port of
N64 0x80004AFC): flag byte LSB-first, 1 = literal; else b0,b1 ->
dist = ((b0 & 0xF0) << 4) | b1 (back from the current output end), len = (b0 & 0xF) + 2;
dist == 0 and len nibble == 0 terminates. No size header."""
import sys

def decode(src):
    out = bytearray(); i = 0; flags = 0; nb = 0; n = len(src)
    while i < n:
        if nb == 0:
            flags = src[i]; i += 1; nb = 8
        bit = flags & 1; flags >>= 1; nb -= 1
        if bit:
            out.append(src[i]); i += 1
        else:
            b0, b1 = src[i], src[i + 1]; i += 2
            dist = ((b0 & 0xF0) << 4) | b1; ln = b0 & 0xF
            if dist == 0 and ln == 0:
                break
            s = len(out) - dist
            for k in range(ln + 2):
                out.append(out[s + k])
    return bytes(out)

if __name__ == '__main__':
    d = decode(open(sys.argv[1], 'rb').read())
    if len(sys.argv) > 2: open(sys.argv[2], 'wb').write(d)
    print(len(d), d[:16].hex())
