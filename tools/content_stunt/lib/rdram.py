#!/usr/bin/env python3
"""RDRAM dump access. mupen64plus dumps are word-swapped (host LE words);
load_rdram() detects and de-swaps them so every accessor is big-endian N64."""
import array, struct

BASE = 0x80000000
SIZE = 0x800000


def deswap(data):
    a = array.array('I', data)
    a.byteswap()
    return a.tobytes()


def looks_swapped(data):
    # the libultra exception vector at 0x80000000 starts 'lui k0,0x80xx'.
    w = struct.unpack_from('>I', data, 0)[0]
    if (w & 0xFFFFFF00) == 0x3C1A8000:      # lui k0,0x80xx (exception vector)
        return False
    if (struct.unpack_from('<I', data, 0)[0] & 0xFFFFFF00) == 0x3C1A8000:
        return True
    raise ValueError('cannot tell RDRAM byte order (word0=%08x)' % w)


class RDRAM:
    def __init__(self, path):
        d = open(path, 'rb').read()
        if len(d) != SIZE:
            raise ValueError('%s: expected 8 MB RDRAM, got %d bytes' % (path, len(d)))
        self.swapped_on_disk = looks_swapped(d)
        self.d = deswap(d) if self.swapped_on_disk else d
        self.path = path

    def ok(self, a, n=1):
        return BASE <= a and a + n <= BASE + SIZE

    def rd(self, a, n):
        if not self.ok(a, n):
            raise IndexError('RDRAM read out of range: %08x+%d' % (a, n))
        o = a - BASE
        return self.d[o:o + n]

    def u8(self, a):
        return self.d[a - BASE]

    def u16(self, a):
        return struct.unpack_from('>H', self.d, a - BASE)[0]

    def s16(self, a):
        return struct.unpack_from('>h', self.d, a - BASE)[0]

    def u32(self, a):
        return struct.unpack_from('>I', self.d, a - BASE)[0]

    def f32(self, a):
        return struct.unpack_from('>f', self.d, a - BASE)[0]

    def cstr(self, a, n):
        return self.rd(a, n).split(b'\0')[0].decode('ascii', 'replace')
