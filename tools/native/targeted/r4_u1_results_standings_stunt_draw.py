"""Seeds for results_standings_stunt_draw (0x80101D84), the stunt-mode results table: no session calls it. A seed states the entry (the number of cars, the player slot of each row,
the number of human players, the handle and note words of each player, the two scores of each slot, the header strings) and the callee log the original makes: the cell
boxes (their colour word is the player's colour; `ins` below states it for inject_in.py, the words the box callee reads), the display-lock font changes, the colour and
text calls of every cell. The reference records the result (seed_cases.py); the identity run of the reference passes the `ins` words first."""
import struct

SP = 2155979792
FP = (SP - 0x188) & ~7
COL, NAME, NUM = FP + 0x134, FP + 0x68, FP + 0x150
LOCK = 0x801461D0
RECV, SEND, FONT, SPRINTF, DRAW, DEPTH, COLOR = 0x80007270, 0x800075E0, 0x800B4200, 0x800B4360, 0x800B71D4, 0x800B65B4, 0x800B74A0
BOX, ELLIPSIS = 0x80100D5C, 0x800BE7BC
F0, FM1 = ('f', 0), ('f', 0xBF800000)
NUMCARS, SLOTS, NUMHUMANS, PLAYERS, COLORS = 0x80152744, 0x80143F54, 0x8014A108, 0x8014A118, 0x801146AC
KEY, BEST = 0x8015204C, 0x80152040
STRS_PTR, STRS = 0x8017A4E4, 0x8019D504
HDR_STR_BEST, HDR_STR_TOTAL = 0x8019E208, 0x8019E354
ROM_NAME = 0x80120344
_INS = []


def s16(v):
    v &= 0xFFFF
    return v - 0x10000 if v & 0x8000 else v


def setb(words, addr, v):
    wa = addr & ~3
    sh = 24 - 8 * (addr & 3)
    words[wa] = (words.get(wa, 0) & ~(0xFF << sh)) | ((v & 0xFF) << sh)


def seth(words, addr, v):
    wa = addr & ~3
    sh = 16 - 8 * (addr & 2)
    words[wa] = (words.get(wa, 0) & ~(0xFFFF << sh)) | ((v & 0xFFFF) << sh)


def colour(slot):
    b = [0, 0, 0, 0xC0]
    if slot == 0:
        b[2] = 0x80
    elif slot == 1:
        b[0] = 0x80
    elif slot == 2:
        b[1] = 0x80
        b[0] = 0x80
    elif slot == 3:
        b[1] = 0x80
    return struct.unpack('>I', bytes(b))[0]


def ins(D):
    seeds(D)
    return list(_INS)


def seeds(D):
    out = []
    del _INS[:]

    def one(ncars, slots, humans, scores):
        words = {STRS_PTR: STRS, STRS + 0x208: HDR_STR_BEST, STRS + 0x354: HDR_STR_TOTAL}
        setb(words, NUMCARS, ncars)
        for i in range(4):
            setb(words, SLOTS + i, slots[i])
        seth(words, NUMHUMANS, humans)
        for p in range(4):
            h = 0x80300000 + 0x40 * p
            note = 0x80310000 + 0x100 * p
            words[PLAYERS + 76 * p + 0x48] = h
            words[h] = note
            words[COLORS + 4 * p] = 0x11110000 + p
            words[KEY + 120 * p] = scores[p][0] & 0xFFFFFFFF
            words[BEST + 120 * p] = scores[p][1] & 0xFFFFFFFF
        nrows = ncars + 1
        kids = []
        seed_ins = {}
        for r in range(nrows):
            for c in range(3):
                if r == 0 and c == 0:
                    continue
                slot = slots[r - 1] if (c > 0 and r > 0) else None
                col = colour(slot) if slot is not None else colour(-1)
                seed_ins[len(kids)] = [(COL, col)]
                kids.append(D.kid(BOX, [c * 60 + 70, 60, COL, r * 14 + 36, 14]))
        kids += [D.kid(DEPTH, [F0])]

        def lock(sel):
            kids.extend([D.kid(RECV, [LOCK, 0, 1]), D.kid(FONT, [sel]), D.kid(SEND, [LOCK, 0, 0])])

        lock(11)
        for r in range(nrows):
            for c in range(3):
                if r == 0 and c == 0:
                    continue
                if c == 0:
                    lock(11)
                    slot = slots[r - 1]
                    if slot < humans:
                        kids.append(D.kid(COLOR, [0x11110000 + slot]))
                        s6 = 0x80310000 + 0x100 * slot + 0x14
                    else:
                        s6 = ROM_NAME
                        kids.append(D.kid(COLOR, [4]))
                    kids.append(D.kid(ELLIPSIS, [NAME, s6, 60]))
                    kids.append(D.kid(DRAW, [100, (r * 14 + 43) & 0xFFFFFFFF, NAME]))
                    lock(11)
                    continue
                if r == 0:
                    lock(12)
                    kids.append(D.kid(COLOR, [1]))
                    s6 = HDR_STR_BEST if c == 1 else HDR_STR_TOTAL
                elif c == 1:
                    kids.append(D.kid(COLOR, [1]))
                    s6 = NUM
                    kids.append(D.kid(SPRINTF, [NUM, 0x8012034C, scores[slots[r - 1]][0] & 0xFFFFFFFF], 0))
                else:
                    kids.append(D.kid(COLOR, [1]))
                    s6 = NUM
                    kids.append(D.kid(SPRINTF, [NUM, 0x80120350, scores[slots[r - 1]][1] & 0xFFFFFFFF], 0))
                kids.append(D.kid(DRAW, [s16(c * 60 + 100) & 0xFFFFFFFF, s16(r * 14 + 43) & 0xFFFFFFFF, s6]))
                lock(11)
        kids.append(D.kid(DEPTH, [FM1]))
        out.append({'args': [], 'words': words, 'kids': kids})
        _INS.append(seed_ins)

    sc = [(100, 7), (-5, 0x7FFFFFFF), (0, -1), (123456, 99)]
    one(0, [0, 1, 2, 3], 1, sc)
    one(1, [0, 1, 2, 3], 1, sc)
    one(2, [1, 0, 3, 2], 2, sc)
    one(3, [2, 3, 0, 1], 4, sc)
    one(3, [3, 2, 1, 0], 0, sc)
    one(3, [0, 1, 2, 3], 3, sc[::-1])
    one(2, [3, 3, 0, 0], 4, sc)
    one(1, [2, 0, 0, 0], 2, [(1, 2)] * 4)
    return out
