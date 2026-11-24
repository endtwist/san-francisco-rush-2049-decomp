"""Seeds for hwGetPos (0x80014C18), which no recorded session calls: the voice index over the 32 hardware voices (a larger index is a fault by design: the table has 32 entries) with the position word of every voice (the word at +0x14 of the 104-byte entries at 0x801A8540) holding a distinct value and the voice slot pointer (0x80038294) naming the table.
Entry only; the reference records the result (seed_cases.py)."""
import r5_u11_lib as L

TEMPLATE = {'addr': 0x80014C18, 'sym': b'game/audio/musyx/hwGetPos.c', 'ret': 'i', 'sp': 0x8081A000}

AV, ES = 0x801A8540, 104
SLOTS = 0x80038294


def seeds(D):
    out = []
    for idx in range(32):
        for variant in range(3):
            w = {SLOTS: AV}
            for v in range(32):
                w[AV + ES * v + 0x14] = (0x01000000 * (v + 1) + 0x00010203 * variant + v * 7) & 0xFFFFFFFF if variant < 2 else (0xFFFFFFFF if v % 2 else 0x80000000 | v)
            out.append({'args': [idx], 'words': w})
    return out
