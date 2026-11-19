"""Seeds for hud_speed_bg_anim (0x800EFEA8): the two visibility rules (mode 1 hides with two or more players, mode 2 with fewer than two)
taken at their boundaries, on the paths that return before the text metrics are looked up (one UpdateBlit call, or none when the hide byte
already has the value). Entry only; the reference records the result (seed_cases.py); the declared callee log is checked."""
BLIT = 0x80146210 + 64 * 3
UPDATE = 0x80094EC8
NPLAYERS = 0x80151AD0           # s16 (high half of the word)
SPEEDO_ON = 0x8015F72C          # s8 (high byte of the word)


def seeds(D):
    out = []
    for kind in (0, 1, 2, 3):
        for n in (1, 2, 3):
            for idx in (0, 1):
                for hide0 in (0, 1):
                    words = {BLIT + 0x2C: (kind << 4) | idx, BLIT + 0x18: hide0 << 8, NPLAYERS: n << 16, SPEEDO_ON: 0}
                    hide = 1 if (kind == 1 and n >= 2) or (kind == 2 and n < 2) else int(not (idx < n))
                    kids = []
                    if hide != hide0:                       # the rule changes the hide byte: one UpdateBlit
                        kids.append(D.kid(UPDATE, [BLIT]))
                    if hide == 0:                           # visible by the rule, hidden next because speedo_on is 0: a second one
                        kids.append(D.kid(UPDATE, [BLIT]))
                    out.append({'args': [BLIT], 'words': words, 'kids': kids})
    return out
