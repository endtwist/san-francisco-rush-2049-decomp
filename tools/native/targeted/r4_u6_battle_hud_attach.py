"""Seeds for battle_hud_attach (0x8038C910): the player's HUD handle at and around the sign test (-1, -2, 0, 1, 32767), the four players, every car type of the mount
table, and handles the scene-node creation answers (zero, small, negative, past the halfword). Entry only; the reference (the unconverted port) records the result
(seed_cases.py)."""

TEMPLATE = {'addr': 0x8038C910, 'sym': b'game/battle/battle_hud_attach.c', 'ret': 'v', 'sp': 0x8081A000}
CARD = 0x80152818
CARS = 0x8014A250
CREATE, POSE = 0x800AF5E0, 0x8008D6FC


def seeds(D):
    out = []
    for p in range(4):
        for hv in (-1, -2, -32768, 0, 1, 100, 32767):
            for h in (0, 5, -1, 40000, 0x12345):
                for ty in ((0, 7, 12) if (hv in (-1, 0) and h in (5, 40000)) else (3,)):
                    w = {0x8011ED04: 0x01000000}
                    hud = CARD + p * 952 + 0x2F4
                    w[hud] = (0x7777 << 16) | (hv & 0xFFFF)
                    w[0x8002EB90] = 0x3F000000 + p
                    w[0x80142970] = 0x1234ABCD                          # the HUD texture id: the low halfword
                    w[0x80139320 + p * 64] = 0xDEAD0000 + p
                    w[CARS + p * 0x808 + 8] = ty << 24
                    kids = []
                    if hv < 0:
                        hh = h & 0xFFFFFFFF
                        sh = ((h & 0xFFFF) ^ 0x8000) - 0x8000
                        kids.append(D.kid(CREATE, [0xABCD, 15, 0xDEAD0000 + p, 0x2000, p, 0xFFFFFFFF, 1], hh))
                        kids.append(D.kid(POSE, [sh & 0xFFFFFFFF, 0x803943A4 + 0x9C + 12 * ty, 0]))
                    out.append({'args': [p], 'words': w, 'kids': kids})
    return out
