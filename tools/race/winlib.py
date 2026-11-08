"""Helpers for the /tmp/m64ctl per-frame RDRAM windows (word-swapped dumps).

win_<frame>.bin = RDRAM[0x13C000, 0x160000) captured every 30 frames by the
m64play/m64ctl FrameCallback (see /tmp/m64ctl/m64play.c).  Dumps are
word-swapped (mupen64plus quirk): every 4-byte word is byte-reversed.
"""
import glob, os, re, struct

WIN_BASE = 0x8013C000
WIN_SIZE = 0x24000
CAR_BASE = 0x8014A250
CAR_STRIDE = 0x808


def deswap(b):
    a = bytearray(b)
    for i in range(0, len(a) - 3, 4):
        a[i], a[i + 1], a[i + 2], a[i + 3] = a[i + 3], a[i + 2], a[i + 1], a[i]
    return bytes(a)


class Mem:
    """Big-endian view of a de-swapped RDRAM slice starting at `base`."""
    def __init__(self, data, base):
        self.d = data
        self.base = base

    def has(self, a, n=1):
        o = (a & 0x1FFFFFFF) - (self.base & 0x1FFFFFFF)
        return 0 <= o and o + n <= len(self.d)

    def _o(self, a, n):
        o = (a & 0x1FFFFFFF) - (self.base & 0x1FFFFFFF)
        if o < 0 or o + n > len(self.d):
            raise IndexError(hex(a))
        return o

    def u8(self, a): return self.d[self._o(a, 1)]
    def s8(self, a): return struct.unpack_from('>b', self.d, self._o(a, 1))[0]
    def u16(self, a): return struct.unpack_from('>H', self.d, self._o(a, 2))[0]
    def s16(self, a): return struct.unpack_from('>h', self.d, self._o(a, 2))[0]
    def u32(self, a): return struct.unpack_from('>I', self.d, self._o(a, 4))[0]
    def s32(self, a): return struct.unpack_from('>i', self.d, self._o(a, 4))[0]
    def f32(self, a): return struct.unpack_from('>f', self.d, self._o(a, 4))[0]
    def raw(self, a, n): o = self._o(a, n); return self.d[o:o + n]


def load_win(path):
    with open(path, 'rb') as f:
        return Mem(deswap(f.read()), WIN_BASE)


def load_full(path):
    with open(path, 'rb') as f:
        return Mem(deswap(f.read()), 0x80000000)


def list_wins(d):
    out = []
    for p in glob.glob(os.path.join(d, 'win_*.bin')):
        m = re.search(r'win_(\d+)\.bin$', p)
        out.append((int(m.group(1)), p))
    out.sort()
    return out


def car(i):
    return CAR_BASE + CAR_STRIDE * i
