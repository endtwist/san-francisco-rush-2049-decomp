"""Seeds for object_rotate_countdown_update (0x8010E828), which no recorded session calls: an effect node whose model has a frame counter
(s16 at +90), the rotation vector address at +108 and the UV matrix at +20. Modes 0 and non-zero, the walk-disable word set and clear, counters
0, 1, 5 and negative. Entry only; the reference records the result (seed_cases.py)."""
TEMPLATE = {'addr': 0x8010E828, 'sym': b'', 'ret': 'v'}

NODE = 0x80138880        # effect_node_pool[0]
MODEL = 0x80301000
ANGLES = 0x80302000
WALK = 0x801170FC
FREE = 0x8009079C
ROT = 0x800D03DC


def seeds(D):
    out = []
    for mode in (0, 1):
        for walk in (0, 1):
            for cnt in (0, 1, 5, 0xFFFF):
                words = {NODE + 12: MODEL, MODEL + 88: (7 << 16) | cnt, MODEL + 108: ANGLES, WALK: walk,
                         MODEL + 20: 0x3F800000, MODEL + 24: 0x3E800000, MODEL + 28: 0xBE800000,
                         ANGLES: 0x3DCCCCCD, ANGLES + 4: 0, ANGLES + 8: 0xBDCCCCCD}
                kids = []
                if mode == 0:
                    kids.append(D.kid(FREE, [NODE, 1]))
                if walk == 0:
                    c = cnt
                    if c != 0:
                        kids.append(D.kid(ROT, [ANGLES, MODEL + 20], 0, [(MODEL + 20, 0x3F7FFFFF)]))
                        c = (c - 1) & 0xFFFF
                    if c == 0:
                        kids.append(D.kid(FREE, [NODE, 1]))
                out.append({'args': [NODE, mode], 'words': words, 'kids': kids})
    return out
