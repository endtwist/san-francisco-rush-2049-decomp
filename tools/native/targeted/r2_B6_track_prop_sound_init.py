"""Seeds for track_prop_sound_init (0x8010D85C), which no recorded session calls: an effect node whose model name contains "BLU", "GRN" or neither
and whether "_OFF" and a team digit follow. Mode 0 and non-zero, the walk-disable word set and clear, the setup flag (bit 0 of the model byte +4) set
and clear, the language byte 1 and 3. Entry only; the reference records the result (seed_cases.py)."""
TEMPLATE = {'addr': 0x8010D85C, 'sym': b'', 'ret': 'v'}

NODE = 0x80138880
MODEL = 0x80301000
NAME = 0x80303000
WALK = 0x801170FC
LANG = 0x80140BDC
PALS = 0x80118E08
FREE = 0x8009079C
STRSTR = 0x800A464C
PALFIND = 0x800B0F68
S_BLU, S_GRN, S_OFF = 0x80121DA0, 0x80121DA4, 0x80121DA8
STACK = 0x8081A100
PAL = [0x80122000, 0x80122010, 0x80122020]


def seeds(D):
    out = []
    # (BLU found, GRN found, _OFF found, the byte four after it)
    cases = [(1, 0, 0, 0), (0, 1, 0, 0), (0, 0, 0, 0), (1, 0, 1, 0x35), (0, 1, 1, 0x30), (0, 0, 1, 0x39), (0, 0, 1, 0x20), (1, 1, 1, 0x32)]
    for mode in (0, 1):
        for walk in (0, 1):
            for flag in (0, 1):
                for lang in (1, 3):
                    for blu, grn, off, digit in cases:
                        words = {NODE + 12: MODEL, NODE + 4: 0x00070000, NODE + 16: 0x3F800000, NODE + 20: 0x12345678, WALK: walk,
                                 MODEL + 4: 0x02000000 | (flag << 24), MODEL + 12: 0x0000002A, MODEL + 88: 0x00000063,
                                 MODEL + 108: NAME, LANG: lang << 24, NAME + 0x20: (digit << 24) | 0x00112233,
                                 PALS: PAL[0], PALS + 4: PAL[1], PALS + 8: PAL[2]}
                        kids = []
                        if mode == 0:
                            kids.append(D.kid(FREE, [NODE, 1]))
                        elif walk == 0 and flag == 0:
                            kids.append(D.kid(STRSTR, [NAME, S_BLU], NAME if blu else 0))
                            if blu:
                                i = 2
                            else:
                                kids.append(D.kid(STRSTR, [NAME, S_GRN], NAME if grn else 0))
                                i = 1 if grn else 0
                            kids.append(D.kid(PALFIND, [PAL[i], STACK, 0, lang - 1, 1], 0x1000 + i))
                            kids.append(D.kid(STRSTR, [NAME, S_OFF], NAME + 0x1C if off else 0))
                        out.append({'args': [NODE, mode], 'words': words, 'kids': kids})
    return out
