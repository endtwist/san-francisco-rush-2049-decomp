"""Seeds for strlen (0x80007C40): a NUL-terminated string of every length class at every byte alignment of the u8 block lang_data, with nonzero junk before
and zeros / junk after the terminator, byte values 1..255 (the signed range included) and the terminator at the first and the last byte of the block.
Entry only; the reference records the result (seed_cases.py)."""
import random
import r5_u9_lib as L

TEMPLATE = {'addr': 0x80007C40, 'sym': b'strlen', 'ret': 'i', 'sp': 0x8081A000}


def seeds(_):
    rnd = random.Random(0x5712)
    out = []
    lens = list(range(0, 18)) + [23, 24, 25, 31, 32, 33, 63, 64, 65, 100, 127, 128, 129, 255, 256, 257, 511, 512, 1000, 1023, 1024, 4095, 4096]
    for n in lens:
        for al in range(4):
            for tail in (0, 1):
                a = L.BASE + 64 + al + 4 * rnd.randrange(0, 40)
                m = L.Bytes()
                m.put(a - 3, L.junk(rnd, 3, True))
                m.put(a, L.junk(rnd, n, True))
                m.put(a + n, [0])
                m.put(a + n + 1, L.junk(rnd, 6) if tail else [0] * 6)
                out.append({'args': [a], 'words': m.words(), 'kids': []})
    for v in (1, 0x7F, 0x80, 0xFE, 0xFF):
        m = L.Bytes()
        a = L.BASE + 8
        m.put(a, [v] * 9 + [0])
        out.append({'args': [a], 'words': m.words(), 'kids': []})
    for a, data in ((L.BASE, [0]), (L.BASE + L.SIZE - 5, [9, 8, 7, 6, 0]), (L.BASE + L.SIZE - 1, [0])):
        m = L.Bytes()
        m.put(a, data)
        out.append({'args': [a], 'words': m.words(), 'kids': []})
    return out
