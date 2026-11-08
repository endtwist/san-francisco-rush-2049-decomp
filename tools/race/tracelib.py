"""Reader for /tmp/m64-race trace files written by m64race (tools/race/emu).

Record = u32 magic 'RTRC' (host LE), u32 frame, then the raw (word-swapped)
RDRAM ranges below, concatenated.  Each record is exposed as a Mem-like
object answering N64-address reads (big-endian after de-swap)."""
import struct
from winlib import deswap
RANGES = [(0x8002EB80, 0x20), (0x8010FFC0, 0x740), (0x8014A100, 0x41A0), (0x80151C00, 0x2C00)]
RECSZ = 8 + sum(n for _, n in RANGES)


class TMem:
    def __init__(self, blob):
        self.parts = []
        o = 0
        for a, n in RANGES:
            self.parts.append((a, n, deswap(blob[o:o + n])))
            o += n

    def _f(self, a, n):
        a |= 0x80000000
        for base, ln, d in self.parts:
            if base <= a and a + n <= base + ln:
                return d, a - base
        raise IndexError(hex(a))

    def has(self, a, n=1):
        try: self._f(a, n); return True
        except IndexError: return False

    def _u(self, a, fmt, n):
        d, o = self._f(a, n); return struct.unpack_from(fmt, d, o)[0]
    def u8(self, a): return self._u(a, '>B', 1)
    def s8(self, a): return self._u(a, '>b', 1)
    def u16(self, a): return self._u(a, '>H', 2)
    def s16(self, a): return self._u(a, '>h', 2)
    def u32(self, a): return self._u(a, '>I', 4)
    def s32(self, a): return self._u(a, '>i', 4)
    def f32(self, a): return self._u(a, '>f', 4)
    def raw(self, a, n): d, o = self._f(a, n); return d[o:o + n]


def frames(path, start=0, stop=None, step=1):
    with open(path, 'rb') as f:
        k = 0
        while True:
            h = f.read(8)
            if len(h) < 8: return
            magic, fr = struct.unpack('<II', h)
            assert magic == 0x43525452, hex(magic)
            blob = f.read(RECSZ - 8)
            if len(blob) < RECSZ - 8: return
            if k >= start and (stop is None or k < stop) and (k - start) % step == 0:
                yield fr, TMem(blob)
            k += 1
