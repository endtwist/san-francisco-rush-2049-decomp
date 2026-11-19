"""Seeds for game_reckon_all (0x800D4EF4): the sessions never have a car 6 or 7 in the game, an excluded car with the byte at 2 or more, or a
single car in the last slot, so the loop bound (6 cars), the in_game test and the exclusion test (< 2) are targeted. Each car that is
processed makes a mat3_copy and a rotateuv call (declared in the callee log; the frame address of the vector is a stack address).
Entry only (seed_cases.py)."""
import r2_b4_lib as L

TEMPLATE = {'addr': 0x800D4EF4, 'sym': b'', 'ret': 'v'}
MAT3_COPY, ROTATEUV = 0x8008D6B0, 0x800D03DC
D_ = None


def car(i):
    return 0x8014A250 + 2056 * i


def rec(i):
    return 0x80152818 + 952 * i


def one(t, ingame, excl, lasttime=1.0, fudge=2.0):
    """ingame / excl: a value per slot 0..6 (slot 6 is outside the loop)"""
    fp = L.fp_of(16)
    words = {}
    kids = []
    for i in range(7):
        m = car(i)
        words[m + 1988] = (i & 0xFFFF) << 16 | 0                 # slot_7C6 (not used here)
        words[m + 1992] = (ingame[i] & 0xFFFF) << 16
        words[rec(i) + 0x358] = (excl[i] & 0xFF) << 16
        words[m + 1812] = L.fb(lasttime + i)
        words[m + 2036] = L.fb(fudge)
        for k in range(3):
            words[m + 544 + 4 * k] = L.fb(1.5 + k + i)
            words[m + 556 + 4 * k] = L.fb(10.0 * i + k)
            words[m + 76 + 4 * k] = L.fb(0.25 * (k + 1))
        if i < 6 and ingame[i] and excl[i] < 2:
            kids.append(D_.kid(MAT3_COPY, [m + 748, m + 1952], 0))
            kids.append(D_.kid(ROTATEUV, [fp, m + 1952], 0))
    return {'args': [('f', L.fb(t))], 'words': words, 'kids': kids}


def seeds(D):
    global D_
    D_ = D
    L.use_sp(0x800D4EF4)
    out = []
    z = [0] * 7
    out.append(one(5.0, [1] * 7, z))
    out.append(one(6.0, [1, 1, 1, 1, 1, 1, 0], z))
    out.append(one(7.0, [0, 0, 0, 0, 0, 1, 1], z))                 # only the last slot of the loop (and one outside it)
    out.append(one(8.0, [0, 0, 0, 0, 0, 0, 1], z))                 # nothing in the loop
    out.append(one(9.0, [0] * 7, z))
    for e in (1, 2, 3, 127, 255):
        for slot in (0, 3, 5):
            ex = [0] * 7
            ex[slot] = e
            out.append(one(10.0 + e, [1] * 7, ex))
    out.append(one(11.0, [1, 0, 1, 0, 1, 0, 1], [0, 0, 2, 0, 1, 3, 0]))
    out.append(one(12.0, [-1, 2, 0x7FFF, 0, 1, 1, 1], z))
    return out
