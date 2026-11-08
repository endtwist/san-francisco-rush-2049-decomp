"""RDRAM dump loader (handles mupen64plus word-swapped dumps).
A dump is 'swapped' if the ovl1 chunk magic FEDCBA98 reads reversed, or
(module unloaded) if the boot entry check fails; callers may force."""
import struct
MAGIC = bytes.fromhex('fedcba98')
def deswap(b):
    a = bytearray(b)
    for i in range(0, len(a) - 3, 4):
        a[i:i+4] = a[i:i+4][::-1]
    return bytes(a)
def load(path, force=None):
    d = open(path, 'rb').read()
    if force is None:
        sw = d[0x38A3E0:0x38A3E4] == MAGIC[::-1]
        if not sw and d[0x38A3E0:0x38A3E4] != MAGIC:
            # fall back: libultra osTvType region heuristic not reliable; check code at 0x80000400 (lui)
            sw = (d[0x400+3] & 0xFC) == 0x3C
    else:
        sw = force
    return Ram(deswap(d) if sw else d)
class Ram:
    def __init__(self, b): self.b = bytearray(b)
    def off(self, a): return (a & 0x1FFFFFFF)
    def u8(self, a): return self.b[self.off(a)]
    def s8(self, a): v = self.u8(a); return v - 256 if v & 0x80 else v
    def u16(self, a): return struct.unpack_from('>H', self.b, self.off(a))[0]
    def s16(self, a): return struct.unpack_from('>h', self.b, self.off(a))[0]
    def u32(self, a): return struct.unpack_from('>I', self.b, self.off(a))[0]
    def s32(self, a): return struct.unpack_from('>i', self.b, self.off(a))[0]
    def f32(self, a): return struct.unpack_from('>f', self.b, self.off(a))[0]
    def cstr(self, a, n=64):
        o = self.off(a); e = self.b.find(b'\0', o, o + n)
        return self.b[o:e if e >= 0 else o + n].decode('latin1')
    def slice(self, a, n): o = self.off(a); return bytes(self.b[o:o+n])
