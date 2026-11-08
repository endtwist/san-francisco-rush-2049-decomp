"""Shared RDRAM helpers for the objects workstream.
mupen64plus dumps are word-swapped (each 4-byte word byte-reversed); load()
de-swaps when `swapped` is True."""
import struct

def deswap(b):
    n = len(b) & ~3
    out = bytearray(n)
    out[0::4] = b[3:n:4]; out[1::4] = b[2:n:4]; out[2::4] = b[1:n:4]; out[3::4] = b[0:n:4]
    return bytes(out)

class Ram:
    def __init__(self, path, swapped=None, base=0x80000000):
        b = open(path, 'rb').read()
        if swapped is None:
            # auto: boot entry word at phys 0x400 is 0x3C088003 (lui t0,0x8003)
            # in a big-endian image; word-swapped dumps hold 0x0380083C.
            swapped = b[0x400:0x404] == bytes.fromhex('0380083C')
        self.b = deswap(b) if swapped else b
        self.base = base
    def rd(self, a, n): o = a - self.base; return self.b[o:o+n]
    def u32(self, a): return struct.unpack('>I', self.rd(a, 4))[0]
    def s32(self, a): return struct.unpack('>i', self.rd(a, 4))[0]
    def u16(self, a): return struct.unpack('>H', self.rd(a, 2))[0]
    def s16(self, a): return struct.unpack('>h', self.rd(a, 2))[0]
    def f32(self, a): return struct.unpack('>f', self.rd(a, 4))[0]
    def cstr(self, a, n): return self.rd(a, n).split(b'\0')[0].decode('ascii', 'replace')

def _u8(self, a): return self.rd(a, 1)[0]
def _s8(self, a): v = self.rd(a, 1)[0]; return v - 256 if v > 127 else v
Ram.u8 = _u8; Ram.s8 = _s8
