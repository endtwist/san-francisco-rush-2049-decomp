#!/usr/bin/env python3
"""Reader for m64hi per-frame window dumps (w_NNNNN.bin). Windows must match emu/m64hi.c."""
import struct, glob, os
WINDOWS = [(0x0002EB60, 0x10), (0x00111940, 0x40), (0x0013FEC0, 0x40), (0x001403C0, 0x10),
           (0x00140620, 0x20), (0x00143A00, 0x10), (0x00149440, 0x10), (0x00149780, 0x10),
           (0x00149AF0, 0x2A0), (0x0014A100, 0x150), (0x0014A250, 0x808), (0x00156940, 0x400),
           (0x00152818, 0x3B8), (0x001170F0, 0x10), (0x001174B0, 0x10), (0x00140A00, 0x10),
           (0x0013F1D0, 0x10), (0x0013F2F0, 0x10), (0x00151AD0, 0x10),
           (0x001543C0, 0x10), (0x00157230, 0x10), (0x001613A0, 0x10), (0x00118E10, 0x20)]
def deswap(b):
    n = len(b)//4
    return struct.pack(">%dI" % n, *struct.unpack("<%dI" % n, b[:n*4]))
class Frame:
    def __init__(self, path):
        raw = open(path, "rb").read(); self.m = {}; o = 0
        for a, l in WINDOWS:
            self.m[a | 0x80000000] = deswap(raw[o:o+l]); o += l
    def bytes(self, addr, n):
        for a, b in self.m.items():
            if a <= addr and addr + n <= a + len(b): return b[addr-a:addr-a+n]
        raise KeyError(hex(addr))
    def u8(self, a): return self.bytes(a,1)[0]
    def s8(self, a): return struct.unpack(">b", self.bytes(a,1))[0]
    def u16(self, a): return struct.unpack(">H", self.bytes(a,2))[0]
    def s16(self, a): return struct.unpack(">h", self.bytes(a,2))[0]
    def u32(self, a): return struct.unpack(">I", self.bytes(a,4))[0]
    def f32(self, a): return struct.unpack(">f", self.bytes(a,4))[0]
def load_run(d):
    fr = {}
    for p in sorted(glob.glob(os.path.join(d, "w_*.bin"))):
        fr[int(os.path.basename(p)[2:7])] = Frame(p)
    return fr
