#!/usr/bin/env python3
"""mkgcfx.py — cut GCFX fixture slices (gzip) from a full RDRAM dump.

usage: mkgcfx.py DUMP OUT.gcfx.gz LO-HI [LO-HI ...]
Byte order of DUMP is auto-detected from the boot word at phys 0x400
(0x3C088003, references/boot-and-threads.md); raw mupen64plus dumps are word-swapped.
GCFX = "GCFX" u32 1 u32 count {u32 addr u32 len bytes} "END!" (core.h)."""
import gzip, struct, sys

def load(path):
    d = bytearray(open(path, 'rb').read())
    w = struct.unpack('>I', d[0x400:0x404])[0]
    if w == 0x3C088003:
        return bytes(d)
    if struct.unpack('<I', d[0x400:0x404])[0] == 0x3C088003:
        for i in range(0, len(d), 4):
            d[i:i+4] = d[i:i+4][::-1]
        return bytes(d)
    raise SystemExit('unrecognised byte order: ' + path)

def main():
    dump, out = sys.argv[1], sys.argv[2]
    d = load(dump)
    slices = []
    for r in sys.argv[3:]:
        lo, hi = (int(x, 16) for x in r.split('-'))
        slices.append((lo, d[lo & 0x7FFFFF:hi & 0x7FFFFF]))
    b = bytearray(b'GCFX' + struct.pack('>II', 1, len(slices)))
    for a, s in slices:
        b += struct.pack('>II', a, len(s)) + s
    b += b'END!'
    with gzip.open(out, 'wb', 9) as f:
        f.write(b)
    print(out, len(slices), 'slices', len(b), 'bytes raw')

if __name__ == '__main__':
    main()
