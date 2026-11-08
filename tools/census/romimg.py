"""Static memory image of Rush 2049 code from the ROM only (no dumps).

boot segment: ROM 0x1000..0x2F4E0 -> 0x80000400 (IPL3 copy; boot pointers at 0x8002B020/24)
game code   : raw DEFLATE at ROM 0xB0CB10 -> 0x80086A50
ovl_a / ovl_b: raw DEFLATE at ROM *(0x8002B020) / *(0x8002B024) -> 0x8038A400
"""
import os, struct, zlib

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
ROM_PATH = os.environ.get('GC_ROM', os.path.join(ROOT, 'San Francisco Rush 2049 (USA).z64'))

BOOT_ROM = (0x1000, 0x2F4E0)
BOOT_VRAM = 0x80000400
GAME_ROM = 0xB0CB10
GAME_VRAM = 0x80086A50
OVL_VRAM = 0x8038A400

def rom():
    return open(ROM_PATH, 'rb').read()

def inflate_at(r, off, maxlen=0x200000):
    """Returns (data, compressed_length)."""
    d = zlib.decompressobj(-15)
    out = d.decompress(r[off:off + maxlen])
    if not d.eof:
        raise ValueError('stream at 0x%X did not end' % off)
    used = maxlen - len(d.unused_data) if off + maxlen <= len(r) else (len(r) - off) - len(d.unused_data)
    return out, used

def be32(b, o):
    return struct.unpack_from('>I', b, o)[0]

class Image:
    def __init__(self, r=None, overlay=None):
        self.r = r or rom()
        self.segs = []  # (vram, bytes)
        self.segs.append((BOOT_VRAM, self.r[BOOT_ROM[0]:BOOT_ROM[1]]))
        g, self.game_clen = inflate_at(self.r, GAME_ROM)
        self.segs.append((GAME_VRAM, g))
        self.ovl_rom = {k: be32(self.r, a - BOOT_VRAM + BOOT_ROM[0]) for k, a in (('a', 0x8002B020), ('b', 0x8002B024))}
        if overlay:
            o, _ = inflate_at(self.r, self.ovl_rom[overlay])
            self.segs.append((OVL_VRAM, o))
    def read(self, a, n):
        for v, b in self.segs:
            if v <= a and a + n <= v + len(b):
                return b[a - v:a - v + n]
        raise KeyError(hex(a))
    def w(self, a):
        return be32(self.read(a, 4), 0)
