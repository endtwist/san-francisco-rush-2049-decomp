"""Seeds for macSetExternalKeyoff (0x80021700), which no recorded session calls: the voice table (0x8004BEB8, 416 bytes per entry; the identifier is the word at +0x60, the flags the word at +0x24) with the voice identifiers held at distinct values, the argument id equal to the identifier of a voice (the flags get bit 3 set and the result is 0), different in the high bits only, and 0xFFFFFFFF; the low byte of the id stays inside the 32 voices (the rest is a fault by design).
Entry only; the reference records the result (seed_cases.py)."""
import random
import r5_u11_lib as L

TEMPLATE = {'addr': 0x80021700, 'sym': b'game/audio/musyx/macSetExternalKeyoff.c', 'ret': 'i', 'sp': 0x8081A000}

VT = 0x8004BEB8
ES = 416


def seeds(D):
    out = []
    n = 0
    for idx in (0, 1, 7, 15, 30, 31):
        for kind in range(7):
            for flags in (0, 8, 0xFFFFFFF7, 0x12345678, 0x80000000):
                n += 1
                ident = (0x100 * (n % 200 + 1)) | idx
                w = {}
                for v in range(32):
                    w[VT + ES * v + 0x60] = (0x10000 + v) if v != idx else ident
                    w[VT + ES * v + 0x24] = flags if v == idx else 0x0F0F0F0F
                arg = [ident, ident ^ 0x100, ident ^ 0x80000000, ident & ~0xFF | ((idx + 1) & 31), 0xFFFFFFFF, 0, ident | 0xFF000000][kind]
                if (arg & 0xFF) >= 32 and arg != 0xFFFFFFFF:
                    arg = (arg & ~0xFF) | idx
                out.append({'args': [arg], 'words': w})
    return out
