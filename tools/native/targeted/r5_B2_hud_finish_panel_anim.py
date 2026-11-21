"""Seeds for hud_finish_panel_anim (0x80105EA8): the 22 sessions reach the banner and the mode-4/5/6 texts rarely. A seed states the entry (player count, the
player records' lap counts and slot halfwords, the race records' finished flags, places and times, the game mode, the elimination rule, the lap index and score
words, the box handles, the strings tables) and the callee log the original makes (display-lock font change, the boxes, each text_sprintf with its arguments, each
text_draw_wrapped). The reference records the result (seed_cases.py). A sprintf's effect on the text buffers is not declared: the buffers keep their entry bytes."""
import random
import struct
import sys
import os

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import r2_b4_lib as L  # noqa: E402

TEMPLATE = {'addr': 0x80105EA8, 'sym': b'', 'ret': 'i'}
ADDR = 0x80105EA8
LOCK = 0x801461D0
RECV, SEND, FONT, SPRINTF, DEPTH, COLOR = 0x80007270, 0x800075E0, 0x800B4200, 0x800B4360, 0x800B65B4, 0x800B74A0
LINE, CREATE, PAIR, WRAPPED = 0x800B3F50, 0x800B3B4C, 0x800DC794, 0x800BE078
F0, FM1 = ('f', 0), ('f', 0xBF800000)
NPL, TOTAL, ELIM, MODE = 0x80151AD0, 0x80152734, 0x80142760, 0x8014A110
PREC, GCAR = 0x8014A250, 0x80152818
SLOTS, PLAYERS, LAPIDX, KEY, BOXES = 0x80143F54, 0x8014A118, 0x80144018, 0x8015204C, 0x80154350
LAPW, ANCH = 0x80150B60, 0x80115F28
STRS_PTR, HDR_PTR, STRINGS_PTR = 0x8017A4E4, 0x8017A4EC, 0x8017A4F0
STRS, HDR, STRINGS = 0x8019D504, 0x8019D8BC, 0x8019D934
ORD_BASE = 5            # halfword at HDR + 0x6E: the ordinal section
M = 0xFFFFFFFF


def setb(w, a, v):
    wa = a & ~3
    sh = 24 - 8 * (a & 3)
    w[wa] = (w.get(wa, 0) & ~(0xFF << sh) & M) | ((v & 0xFF) << sh)


def seth(w, a, v):
    wa = a & ~3
    sh = 16 - 8 * (a & 2)
    w[wa] = (w.get(wa, 0) & ~(0xFFFF << sh) & M) | ((v & 0xFFFF) << sh)


def s8(v):
    v &= 0xFF
    return v - 256 if v & 0x80 else v


def s16(v):
    v &= 0xFFFF
    return v - 0x10000 if v & 0x8000 else v


def fb(x):
    return struct.unpack('>I', struct.pack('>f', x))[0]


def f32(x):
    return struct.unpack('>f', struct.pack('>f', x))[0]


def f2u(f):
    if not (f > -2147483649.0 and f < 2147483648.0):
        g = f32(f - 2147483648.0)
        if not (g > -2147483649.0 and g < 2147483648.0):
            return M
        return (int(g) & M) | 0x80000000
    r = int(f)
    r = r & M if r >= 0 else M
    return r


def parts(t):
    whole = f2u(t)
    return (whole // 60) % 100, whole % 60, f2u(f32(t * 1000.0)) % 1000


def seeds(D):
    L.use_sp(ADDR)
    fp = L.fp_of(0x190)
    s7, pos, tm = fp + 0x104, fp + 0xC8, fp + 0xA8
    rnd = random.Random(20261121)
    out = []

    def sx(off):
        return 0x8019E000 + off * 4          # the string the table entry names

    def one(n, mode, elim, total, laps, slots, locked, cars_c, places, ftimes, kinds, me, lapw, lapidx, scores, pl3a3, boxes, box4, heights, anchors, ys):
        w = {STRS_PTR: STRS, HDR_PTR: HDR, STRINGS_PTR: STRINGS}
        for off in (0x208, 0x318, 0x31C, 0x320, 0x324, 0x33C, 0x340, 0x358):
            w[STRS + off] = 0x8019E000 + off * 4
        seth(w, HDR + 0x6E, ORD_BASE)
        seth(w, NPL, n)
        seth(w, TOTAL, total)
        setb(w, ELIM, elim)
        w[MODE] = mode
        setb(w, SLOTS, me)
        w[LAPW] = lapw
        w[BOXES + 16] = box4
        for i in range(6):
            setb(w, PREC + 0x808 * i + 0x7E8, laps[i])
            seth(w, PREC + 0x808 * i + 0x7C6, slots[i])
            setb(w, PREC + 0x808 * i + 0x7CC, kinds[i])
            setb(w, GCAR + 952 * i + 0xEF, locked[i])
            setb(w, GCAR + 952 * i + 0xEE, places[i])
            w[GCAR + 952 * i + 0xF0] = fb(ftimes[i])
            setb(w, GCAR + 952 * i + 0x3A3, pl3a3[i])
        for i in range(4):
            h = 0x80300000 + 0x40 * i
            note = 0x80310000 + 0x100 * i
            w[PLAYERS + 76 * i] = (cars_c[i] & 0xFF) << 24
            w[PLAYERS + 76 * i + 0x48] = h
            w[h] = note
            setb(w, LAPIDX + i, lapidx[i])
            w[KEY + 120 * i] = scores[i] & M
            w[BOXES + 4 * i] = boxes[i]
        for r in range(4):
            for i in range(4):
                w[ANCH + 32 * r + 8 * i] = anchors[r][i][0] & M
                w[ANCH + 32 * r + 8 * i + 4] = anchors[r][i][1] & M
        kids = [D.kid(DEPTH, [F0])]

        def lock(sel):
            kids.extend([D.kid(RECV, [LOCK, 0, 1]), D.kid(FONT, [sel]), D.kid(SEND, [LOCK, 0, 0])])

        def name(i):
            return 0x80310000 + 0x100 * i + 0x14

        lock(10)
        fin = sum(1 for i in range(n) if locked[slots[i]] == 1)
        team = any(total == s8(laps[i]) for i in range(n))
        hb = 0
        if n >= 2 and fin == n and (elim == 0 or team):
            if box4 == 0:
                v = heights[0]
                h = v // 2
                kids.append(D.kid(LINE, [], v))
                kids.append(D.kid(CREATE, [0x5B, (0x6A - h) & M, 0xE5, (h + 0x72) & M, 0xC0, 0, 0, 1], 0x7700))
            kids.append(D.kid(COLOR, [0x16]))
            if kinds[slots[me]] == 1:
                kids.append(D.kid(SPRINTF, [s7, sx(0x320)], 0))
            elif lapw != 0:
                kids.append(D.kid(SPRINTF, [s7, sx(0x324), (lapw + 1) & M, PREC], 0))
            else:
                kids.append(D.kid(SPRINTF, [s7, sx(0x31C), name(me), PREC], 0))
            kids.append(D.kid(WRAPPED, [0xA0, 0x6E, 0xA0, 0x6E, M, 0, s7]))
        kids.append(D.kid(COLOR, [1]))
        for i in range(n):
            if elim != 0 and total != s8(laps[i]):
                continue
            if locked[slots[i]] != 1:
                continue
            x, y = anchors[n - 1][i]
            if n == 4 and i >= 2:
                y += 12
            if boxes[i] == 0:
                v = heights[1]
                h = v * 3 // 2
                kids.append(D.kid(LINE, [], v))
                kids.append(D.kid(CREATE, [(x - 0x45) & M, (y - h - 4) & M, (x + 0x45) & M, (h + y + 4) & M, 0xC0, 0, i * 16, 1], 0x7800 + i))
                kids.append(D.kid(PAIR, [0x7800 + i, 0x80116148 + 8 * i, 0x80116148 + 8 * i + 4]))
            c = cars_c[i] & 0xFF
            if mode == 4:
                kids.append(D.kid(SPRINTF, [s7, 0x80120DBC, name(i), scores[i] & M, sx(0x208)], 0))
            elif mode == 5:
                if lapidx[i] != 1:
                    kids.append(D.kid(SPRINTF, [s7, 0x80120DC8, name(i), sx(0x358)], 0))
                else:
                    mn, sc, ms = parts(ftimes[c])
                    kids.append(D.kid(SPRINTF, [s7, 0x80120DD0, name(i), sx(0x340), mn, sc, ms], 0))
            elif mode == 6:
                kids.append(D.kid(SPRINTF, [s7, 0x80120DE4, name(i), s8(pl3a3[i]) & M, sx(0x208)], 0))
            else:
                place = s8(places[c])
                kids.append(('ORD', place))
                lp = s8(laps[c])
                if total != lp:
                    kids.append(D.kid(SPRINTF, [tm, sx(0x33C), lp & M, total & M], 0))
                else:
                    mn, sc, ms = parts(ftimes[c])
                    kids.append(D.kid(SPRINTF, [tm, 0x80120DF0, sx(0x340), mn, sc, ms], 0))
                kids.append(D.kid(SPRINTF, [s7, 0x80120E00, name(i), pos, tm], 0))
            kids.append(D.kid(WRAPPED, [s16(x) & M, s16(y) & M, 0xA0, 0x6E, M, 0, s7]))
        kids.append(D.kid(DEPTH, [FM1]))
        # the ordinal sprintf (position + ordinal word): its second argument is the table word at STRINGS + (ORD_BASE + place) * 4
        fixed = []
        for k in kids:
            if isinstance(k, tuple):
                place = k[1]
                idx = ORD_BASE + place
                if idx < 0 or idx > 70:
                    return None
                key = STRINGS + 4 * idx
                if key not in w:
                    w[key] = 0x8019E900 + 4 * idx
                fixed.append(D.kid(SPRINTF, [pos, sx(0x318), (place + 1) & M, w[key]], 0))
            else:
                fixed.append(k)
        return {'args': [0], 'words': w, 'kids': fixed}

    for t in range(420):
        n = rnd.choice([1, 2, 2, 3, 4, 4])
        mode = rnd.choice([4, 5, 6, 0, 1, 2, 3, 7, 4, 5, 6, 0])
        elim = rnd.choice([0, 0, 1])
        total = rnd.choice([1, 2, 3])
        slots = list(range(6))
        rnd.shuffle(slots)
        locked = [1 if rnd.random() < 0.85 else rnd.choice([0, 2, -1]) for _ in range(6)]
        cars_c = [rnd.randrange(6) for _ in range(4)]
        laps = [rnd.choice([total, total, total - 1, 0, 5]) for _ in range(6)]
        places = [rnd.randrange(0, 6) for _ in range(6)]
        ftimes = [rnd.choice([0.0, 59.999, 61.25, 125.5, 3599.9, 7200.0, -3.5, 1.0e10, 65.0004]) for _ in range(6)]
        kinds = [rnd.choice([0, 1, 0]) for _ in range(6)]
        me = rnd.randrange(4)
        lapw = rnd.choice([0, 0, 3])
        lapidx = [rnd.choice([0, 1, 1, 2]) for _ in range(4)]
        scores = [rnd.choice([0, 1500, -20, 99999]) for _ in range(4)]
        pl3a3 = [rnd.choice([0, 3, -2, 127]) for _ in range(6)]
        boxes = [rnd.choice([0, 0x7000 + k]) for k in range(4)]
        box4 = rnd.choice([0, 0x7777])
        heights = [rnd.randrange(8, 24), rnd.randrange(8, 24)]
        anchors = [[(rnd.randrange(30, 290) - (40 if rnd.random() < 0.1 else 0), rnd.randrange(20, 220)) for _ in range(4)] for _ in range(4)]
        s = one(n, mode, elim, total, laps, slots, locked, cars_c, places, ftimes, kinds, me, lapw, lapidx, scores, pl3a3, boxes, box4, heights, anchors, None)
        if s:
            out.append(s)
    return out
