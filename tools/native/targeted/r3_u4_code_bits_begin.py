"""Seeds for code_bits_begin (0x800DC628): data widths a and checksum widths b around the two limits (byte count (a + b + 7) / 8 of 32 and 33, b of 32
and 33), with the inverse table still to build (flag word 0x801170F8 set) and already built, over a symbol table of 32 codes below 200 and a
bit buffer with set bytes (the clear loop). Entry only; the reference records the result (seed_cases.py)."""

TEMPLATE = {'addr': 0x800DC628, 'sym': b'game/save/code_bits_begin.c', 'ret': 'i', 'sp': 0x8081A538}
PTR, TABLE, PENDING, BUF = 0x80116FE4, 0x8012108C, 0x801170F8, 0x8012E618
INV = 0x80116FE8


def seeds(D):
    out = []
    codes = [(i * 37 + 11) % 199 for i in range(32)]
    for a, b in ((0, 0), (8, 8), (17, 14), (240, 16), (241, 16), (249, 8), (250, 8), (224, 32), (224, 33), (200, 40), (0, 32), (0, 33), (256, 0), (1000, 5)):
        for pending in (1, 0):
            w = {PTR: TABLE, PENDING: pending}
            for i in range(0, 32, 4):
                w[TABLE + i] = (codes[i] << 24) | (codes[i + 1] << 16) | (codes[i + 2] << 8) | codes[i + 3]
            for i in range(8):
                w[BUF + 4 * i] = 0xA5A5A5A5 ^ (i * 0x01010101)
            out.append({'args': [a, b], 'words': w, 'kids': []})
    return out
