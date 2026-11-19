"""Seeds for NewMultiBlit (0x800B37E8): the descriptor's width and height taken at the boundary of `>= 0` (-1, 0, 1), with no animation
function so the callee log is the NewBlit call and the UpdateBlit call only. Entry only; the reference records the result
(seed_cases.py); the declared callee log is checked against what the reference calls."""
TEMPLATE = {'addr': 0x800B37E8, 'sym': b'', 'ret': 'i'}

TABLE = 0x80140300
BLIT2 = 0x80146210 + 64 * 2
NEWBLIT, UPDATE = 0x800B3704, 0x80094EC8


def h(a, b):
    return ((a & 0xFFFF) << 16) | (b & 0xFFFF)


def seeds(D):
    out = []
    for width in (-1, 0, 1):
        for height in (-1, 0, 1):
            words = {TABLE + 0: 0x80119900,                  # texname
                     TABLE + 4: h(3, 5),                     # dulx, duly
                     TABLE + 8: h(width, height),            # width, height
                     TABLE + 12: h(1, 2), TABLE + 16: h(3, 4),   # top, bot / left, right
                     TABLE + 20: 7, TABLE + 24: 200, TABLE + 28: 0, TABLE + 32: 0x80000009}
            kids = [D.kid(NEWBLIT, [0x80119900, 10 + 3, 20 + 5, 0x80000000], BLIT2), D.kid(UPDATE, [BLIT2])]
            out.append({'args': [10, 20, TABLE, 1], 'words': words, 'kids': kids})
    return out
