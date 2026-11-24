"""Seeds for memset (0x80002790): n = 0 up to 4096 (below, at and above the word and 16-byte sizes) at every byte alignment of the u8 block lang_data, over
random background bytes (the bytes before and after the run are checked to stay); fill values 0, 1, 0x7F, 0x80, 0xFF, values above 255 (only the low byte is
stored), 0x80000000 | byte, -1; runs that end at the last byte of the block. Entry only; the reference records the result (seed_cases.py)."""
import random
import r5_u9_lib as L

TEMPLATE = {'addr': 0x80002790, 'sym': b'memset', 'ret': 'i', 'sp': 0x8081A000}


def seeds(_):
    rnd = random.Random(0x2790)
    out = []

    def one(a, n, c):
        m = L.Bytes()
        m.put(a - 4, L.junk(rnd, n + 8))
        out.append({'args': [a, c, n], 'words': m.words(), 'kids': []})

    for n in (0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 11, 12, 13, 15, 16, 17, 31, 32, 33, 64, 100, 255, 256, 257, 1000, 4095, 4096):
        for al in range(4):
            for c in (0, 0x5A, 0xFF):
                one(L.BASE + 32 + al + 4 * rnd.randrange(0, 20), n, c)
    for c in (1, 0x7F, 0x80, 0x100, 0x1FF, 0x1234, 0x80000000, 0x800000A5, 0xFFFFFFFF, 0xFFFFFF00, 0x12345678):
        for al in range(4):
            for n in (1, 5, 13):
                one(L.BASE + 600 + al, n, c)
    for n in (1, 2, 3, 4, 5, 8):
        one(L.BASE + L.SIZE - n, n, 0x77)
    one(L.BASE + 4, 4, 0)
    one(L.BASE + 8, 8, 0)
    return out
