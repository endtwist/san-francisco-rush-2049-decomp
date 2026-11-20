"""Seeds for prompt_box_mark_done (0x800DCCE0), which no recorded session calls (round 3 integration): slot arg2 of player arg1 of the prompt
boxes (0x80153FD8 + 88 * player + 44 * slot, a slot of 2 or more is the next player's), its pressed word (+32) with each of the bits 0 to 2 and with
none of them, other bits set, and its first word (the busy byte) at 0 and at 1. The call plays the menu sound for the pressed word when any of
the bits 0 to 2 is set. Entry only; the reference records the result (seed_cases.py).

    python3 tools/native/targeted/seed_cases.py --cases CASES --ref-tree REF/game --tree game --fn prompt_box_mark_done \
        --spec tools/native/targeted/r3_int_prompt_box_mark_done.py
"""
TEMPLATE = {'addr': 0x800DCCE0, 'sym': b'', 'ret': 'v'}

BASE = 0x80153FD8
SOUND = 0x800B5FC4


def seeds(D):
    out = []
    for p in range(4):
        for s in range(3):
            if p * 2 + s > 7:
                continue
            slot = BASE + 88 * p + 44 * s
            for pressed in (0, 1, 2, 4, 3, 5, 6, 7, 8, 0x10, 0x400, 0x800, 0x7FFFFFF8, 0x80000000, 0xFFFFFFFF, 0x80000001):
                for first in (0x00000000, 0x01000000, 0x00010000):
                    words = {slot: first, slot + 32: pressed}
                    kids = []
                    if pressed & 7:
                        kids.append(D.kid(SOUND, [pressed]))
                    out.append({'args': [p, s], 'words': words, 'kids': kids})
    return out
