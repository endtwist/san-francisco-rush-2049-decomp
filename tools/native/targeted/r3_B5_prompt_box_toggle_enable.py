"""Seeds for prompt_box_toggle_enable (0x800DCD58), which no recorded session calls: slot arg1 of player arg0 of the prompt boxes
(0x80153FD8 + 88 * player + 44 * slot), its pressed word (+32) with the left/right bits (0x400, 0x800), the A bit (2), both, none and
other bits, and its first word (busy byte, enable byte) at 0 and at 1. Entry only; the reference records the result (seed_cases.py)."""
TEMPLATE = {'addr': 0x800DCD58, 'sym': b'', 'ret': 'v'}

BASE = 0x80153FD8
SOUND_LR = 0x800B5F88
SND_PLAY = 0x80092360


def seeds(D):
    out = []
    for p in range(4):
        for s in range(2):
            slot = BASE + 88 * p + 44 * s
            for pressed in (0, 0x400, 0x800, 0xC00, 2, 0x402, 0x802, 0xC02, 4, 0x1000, 0x7FFFF3FD, 0x80000000, 1):
                for first in (0x00000000, 0x01010000, 0x00010000, 0x01000000):
                    words = {slot: first, slot + 32: pressed}
                    kids = []
                    if pressed & 3072:
                        kids.append(D.kid(SOUND_LR, [pressed]))
                    if pressed & 2:
                        kids.append(D.kid(SND_PLAY, [37, 0, 1, 0]))
                    out.append({'args': [p, s], 'words': words, 'kids': kids})
    return out
