"""Seeds for game_results_exit (0x800FFDE8) and results_player_panel_anim (0x80100564): no session calls them. The scene is stated as entry words (player count, the
players' port bytes and profile-slot chain, the joined flags, the result rows' slide-in values / alphas / screen positions, the panel layout words, the rumble-pak flags,
the language tables inside lang_data) and the calls the functions make are declared as the log (the text lock, text_font_set, text_color_set, text_draw,
text_draw_wrapped, text_width, text_ellipsize_to_width, text_sprintf, title_pos_calc, screen_fade_set, screen_dim_curve_set, game_results_exit): a small model of each
function in Python computes the arguments of every call (floats with single-precision rounding). Nothing in a seed is an expectation: the reference records the result
(seed_cases.py); a seed whose log differs from the calls the reference makes is dropped. Entry functions: seeds_exit, seeds_panel."""
import random
import struct

RECV, SEND, FONT, COLOR, DRAW, WRAPPED = 0x80007270, 0x800075E0, 0x800B4200, 0x800B74A0, 0x800B71D4, 0x800BE078
WIDTH, LINEH, ELLIPS, SPRINTF, TITLEPOS = 0x800B3FA4, 0x800B3F50, 0x800BE7BC, 0x800B4360, 0x800A6244
FADE, DIM, GRE, DEPTH = 0x800ED66C, 0x800F6928, 0x800FFDE8, 0x800B65B4
LOCK = 0x801461D0
SP = 0x8081A538
TAB, HTAB, STAB = 0x8019D600, 0x8019E000, 0x8019E100
STRS, HDR, STRINGS = 0x8017A4E4, 0x8017A4EC, 0x8017A4F0
ROWS, LAYOUT, PLAYERS, SLOTS, DEFCAR, PAKS = 0x80111998, 0x80113EE4, 0x8014A118, 0x801391F8, 0x80146150, 0x80144030
CONST = {0x80112A9C: 0x3F800000, 0x80124840: 0x3F32B8C2, 0x8012483C: 0x401C61AA, 0x80124844: 0x3FC90FDB}   # scale, limits (ROM data)
MSG98, MSG94, MSG3A4 = 0x8019DA00, 0x8019DA40, 0x8019DA80
TEMPLATE_EXIT = {'addr': 0x800FFDE8, 'sym': b'game/frontend/game_results_exit.c', 'ret': 'v', 'sp': SP}
TEMPLATE_PANEL = {'addr': 0x80100564, 'sym': b'game/frontend/results_player_panel_anim.c', 'ret': 'i', 'sp': SP}
TEMPLATE = TEMPLATE_EXIT


def s16(v):
    return ((v + 0x8000) & 0xFFFF) - 0x8000


def s32(v):
    return ((v + 0x80000000) & 0xFFFFFFFF) - 0x80000000


def f32(x):
    return struct.unpack('>f', struct.pack('>f', x))[0]


def bits(x):
    return struct.unpack('>I', struct.pack('>f', x))[0]


def fromb(b):
    return struct.unpack('>f', struct.pack('>I', b))[0]


def trunc(x):
    return int(x)


def cdiv(a, b):
    q = abs(a) // abs(b)
    return q if (a >= 0) == (b > 0) else -q


def setb(w, addr, v):
    a = addr & ~3
    sh = 24 - 8 * (addr & 3)
    w[a] = (w.get(a, 0) & ~(0xFF << sh) & 0xFFFFFFFF) | ((v & 0xFF) << sh)


def seth(w, addr, v):
    a = addr & ~3
    sh = 16 - 8 * (addr & 2)
    w[a] = (w.get(a, 0) & ~(0xFFFF << sh) & 0xFFFFFFFF) | ((v & 0xFFFF) << sh)


def frame(size, off):
    return (((SP - size) & ~7) + off)


def lock(D, font):
    return [D.kid(RECV, [LOCK, 0, 1]), D.kid(FONT, [font], 5), D.kid(SEND, [LOCK, 0, 0])]


def out_word(x, y):
    return ((x & 0xFFFF) << 16) | (y & 0xFFFF)


class Scene:
    def __init__(s, rnd):
        r = rnd
        s.n = r.choice([1, 1, 2, 2, 3, 4])
        s.w = dict(CONST)
        seth(s.w, 0x80151AD0, s.n)
        s.gs = r.choice([0, 0x40000, 0x7C0000, 0x800000])
        s.w[0x801174B4] = s.gs
        s.bits = bool(s.gs & 0x7C0000)
        s.depth = r.choice([300.0, 150.0, 512.0, 77.5])
        s.w[0x80112AB0] = bits(s.depth)
        s.w[STRS] = TAB
        s.w[HDR] = HTAB
        s.w[STRINGS] = STAB
        s.w[TAB + 0x98] = MSG98
        s.w[TAB + 0x94] = MSG94
        s.w[TAB + 0x3A4] = MSG3A4
        for off, v in ((0x20, 3), (0x22, 5), (0x26, 9)):
            seth(s.w, HTAB + off, v)
        for k in range(12):
            s.w[STAB + (9 + k) * 4] = 0x8019DC00 + 0x20 * k       # the rows' strings (header +0x26 = 9)
        s.w[STAB + 3 * 4] = 0x8019DE00                            # header +0x20 = 3: the pak-less label
        for k in range(-1, 4):
            s.w[STAB + (5 + k) * 4] = 0x8019DE40 + 0x20 * (k + 1)   # header +0x22 = 5: the label of a control kind
        s.pak = [r.choice([0, 1]) for _ in range(4)]
        for t in range(4):
            setb(s.w, PAKS + t * 772 + 6, s.pak[t])

    def layout(s, p):
        return LAYOUT + ((s.n - 1) * 4 + p) * 24

    def set_layout(s, p, r):
        a = s.layout(p)
        vals = [r.randint(-40, 300), r.randint(10, 300), r.randint(-9, 90), r.randint(-30, 320), r.randint(-30, 240)]
        # words: +0 y, +4 width, +8 height, +0xC x, +0x10 box y
        for k, v in enumerate(vals):
            s.w[a + 4 * k] = v & 0xFFFFFFFF
        return vals

    def set_player(s, p, port, ctrl10):
        a = PLAYERS + p * 76
        setb(s.w, a + 1, port)
        s.w[a + 0x48] = DEFCAR + 4 * p
        s.w[DEFCAR + 4 * p] = SLOTS + 48 * p
        setb(s.w, SLOTS + 48 * p + 0x2B, ctrl10)


def seeds_exit(D):
    out = []
    r = random.Random(0x5A11)
    for _ in range(360):
        sc = Scene(r)
        n = sc.n
        p = r.randrange(n) if r.random() < 0.9 else r.randrange(4)
        port = r.choice([0, 1, 2, 3, 3, 5, 0])
        port = port if port != 5 or r.random() < 0.2 else r.choice([0, 1, 2, 3])
        ctrl10 = r.choice([0, 1, 2, 3, -1])
        sc.set_player(p, port, ctrl10)
        flag = r.choice([0, 1, 1, 1, 2])
        setb(sc.w, 0x8015418C + p, flag)
        lay = sc.set_layout(p, r)
        # result rows: 12 rows of player p, + rows 12 and 13 for the anchors
        rows = []
        for i in range(14):
            base = ROWS + (p * 17 + i) * 64
            ang = r.choice([0.0, 0.3, 0.69, 0.7, 1.0, 1.5, 1.58, 2.4, 2.5, 3.0, -1.0])
            alpha = r.choice([0, 0, 255, 128, 77])
            pos = [float(r.randint(-50, 400)), float(r.randint(-50, 300)), r.choice([5.0, 12.5, 40.0, 100.0])]
            sc.w[base + 8] = bits(ang)
            for k in range(3):
                sc.w[base + 0x30 + 4 * k] = bits(pos[k])
            setb(sc.w, base + 0x3C, alpha)
            rows.append((base, ang, alpha, pos))
        out.append(model_exit(D, sc, p, port, ctrl10, flag, lay, rows, r))
    return [o for o in out if o]


def title_kid(D, p, pos_addr, cam, x, y):
    out = frame(0xE8, 0xE0)
    return D.kid(TITLEPOS, [p, pos_addr, cam, 0, out], 0, [(out, out_word(x, y))])


def model_exit(D, sc, p, port, ctrl10, flag, lay, rows, r):
    n = sc.n
    scale = 1.0
    if n >= 2:
        scale = f32(scale * 0.5)
    kids = lock(D, 0xB)
    buf = frame(0xE8, 0)
    cam = 0x80150B70 + p * 152
    rec_name = SLOTS + 48 * p
    end = [D.kid(FADE, [('f', bits(-1.0))]), D.kid(DEPTH, [('f', bits(0.0))])]
    words = sc.w
    args = [p]
    if port == 5:
        return {'args': args, 'words': words, 'kids': kids + end}
    if flag != 1 and not sc.bits:
        return {'args': args, 'words': words, 'kids': kids + end}
    px, py = r.randint(-20, 340), r.randint(-20, 250)
    kids.append(title_kid(D, p, ROWS + (p * 17 + 13) * 64 + 0x30, cam, px, py))
    kids += lock(D, 0xB if n >= 2 else 0xD)
    kids.append(D.kid(COLOR, [1]))
    width = 0x96 if n == 1 else 0x45
    kids.append(D.kid(ELLIPS, [buf, rec_name + 0x14, s16(width), rec_name]))
    kids.append(D.kid(DRAW, [s16(px), s16(py), buf]))
    if flag == 0:
        if sc.bits:
            kids += lock(D, 0xA if n == 1 else 0xB)
            kids.append(D.kid(COLOR, [1]))
            y_, w_, h_, x_, by_ = lay
            kids.append(D.kid(WRAPPED, [s16(x_), s16(by_), s16(w_), s16(h_), -1, 0, MSG98]))
        return {'args': args, 'words': words, 'kids': kids + end}
    kids += lock(D, 0xB if n == 1 else 0xC)
    lo, hi, cut = fromb(0x3F32B8C2), fromb(0x401C61AA), fromb(0x3FC90FDB)
    for i in range(12):
        base, ang, alpha, pos = rows[i]
        if lo < ang < hi:
            continue
        if alpha == 0:
            continue
        kids.append(D.kid(FADE, [('f', bits(float(alpha)))]))
        kids.append(D.kid(DIM, [('f', bits(f32(pos[2] - 10.0)))]))
        ox, oy = r.randint(-20, 340), r.randint(-20, 250)
        kids.append(title_kid(D, p, base + 0x30, cam, ox, oy))
        k = 35.0 if i == 10 else 55.0 if i == 11 else 45.0
        d = f32(f32(f32(k * scale) * 300.0) / sc.depth)
        x = trunc(f32(float(ox) - d))
        y = oy
        if ang < cut:
            kids.append(D.kid(COLOR, [1]))
            if sc.pak[port & 3] == 0 and i == 10 and port < 4:
                kids.append(D.kid(COLOR, [3]))
        else:
            kids.append(D.kid(COLOR, [0x16]))
        kids.append(D.kid(DRAW, [s16(x), s16(y), 0x8019DC00 + 0x20 * i]))
        if i == 10:
            d2 = f32(f32(25.0 * scale) * 300.0)
            ox2, oy2 = r.randint(-20, 340), r.randint(-20, 250)
            kids.append(title_kid(D, p, ROWS + (p * 17 + 12) * 64 + 0x30, cam, ox2, oy2))
            x = trunc(f32(float(ox2) - f32(d2 / sc.depth)))
            y = oy2
            if sc.pak[port & 3] == 0:
                s_ = 0x8019DE00
            else:
                s_ = 0x8019DE40 + 0x20 * (ctrl10 + 1)
            kids.append(D.kid(DRAW, [s16(x), s16(y), s_]))
    return {'args': args, 'words': words, 'kids': kids + end}


def seeds_panel(D):
    out = []
    r = random.Random(0x7B22)
    for _ in range(360):
        sc = Scene(r)
        n = sc.n
        ncols = r.choice([1, 3, 5, 8, 12])
        seth(sc.w, 0x8014A10A, ncols)
        per = []
        for p in range(4):
            sc.w[0x80154618 + 4 * p] = r.choice([0, 0, 0, 1, 1, 2])
            port = r.choice([0, 1, 2, 3, 3, 5])
            ctrl10 = r.choice([0, 1, 2, 3, -1])
            sc.set_player(p, port, ctrl10)
            joined = r.choice([0, 1, 1, 2])
            setb(sc.w, 0x8015418C + p, joined)
            lay = sc.set_layout(p, r)
            col = r.choice([0, 1, 5, 0x16])
            sc.w[0x801146AC + 4 * p] = col
            conn = r.choice([0, 1, 1])
            setb(sc.w, 0x80156CF0 + 16 * p, conn)
            scroll = r.choice([0, 0, 1, 3, 9, 12])
            seth(sc.w, 0x8014A100 + 2 * p, scroll)
            sel = r.choice([0, 1, 2, 7, 10, 11, 5])
            seth(sc.w, 0x8014A0F8 + 2 * p, sel)
            per.append((port, ctrl10, joined, lay, col, conn, scroll, sel))
        out.append(model_panel(D, sc, per, ncols, r))
    return [o for o in out if o]


def model_panel(D, sc, per, ncols, r):
    n = sc.n
    kids = [D.kid(DEPTH, [('f', bits(0.0))])]
    blt = r.choice([0, 0x80123456])
    for i in range(n):
        port, ctrl10, joined, lay, col, conn, scroll, sel = per[i]
        state = sc.w[0x80154618 + 4 * i]
        if state == 1:
            kids.append(D.kid(GRE, [i]))
            continue
        kids += lock(D, 0xB)
        if port == 5:
            continue
        if joined != 1 and not sc.bits:
            continue
        y_, w_, h_, x_, by_ = lay
        y = y_
        x = x_
        kids.append(D.kid(COLOR, [col]))
        y += 10
        txt = frame(0x168, 0x114)
        tmp = frame(0x168, 0x104)
        slot = SLOTS + 48 * i
        if conn == 0:
            kids.append(D.kid(SPRINTF, [txt, 0x80120240, i + 1, MSG3A4]))
        else:
            kids.append(D.kid(ELLIPS, [tmp, slot + 0x14, 0x45]))
            kids.append(D.kid(SPRINTF, [txt, MSG94, tmp]))
        w = r.randint(8, 200)
        kids.append(D.kid(WIDTH, [txt, -1], w))
        kids.append(D.kid(DRAW, [s16(x - (w >> 1)), s16(y), txt]))
        kids.append(D.kid(LINEH, [], r.choice([12, 17])))
        if joined == 0:
            if not sc.bits:
                continue
            kids.append(D.kid(COLOR, [1]))
            kids.append(D.kid(WRAPPED, [s16(x_), s16(by_), s16(cdiv(w_, 2)), s16(h_), -1, 0, MSG98]))
            continue
        rx, ry = x_ + 10, y_ + 0x18
        drawn = 0
        for j in range(12):
            if j < scroll:
                continue
            if j == 8:
                continue
            if sc.pak[port & 3] == 0 and j == 10 and port < 4:
                kids.append(D.kid(COLOR, [3]))
            else:
                kids.append(D.kid(COLOR, [0x16 if j == sel else 1]))
            s_ = 0x8019DC00 + 0x20 * j
            wj = r.randint(8, 120)
            kids.append(D.kid(WIDTH, [s_, -1], wj))
            if j == 11:
                cx = s16(x_)
                ty = s16(ry)
                kids.append(D.kid(DRAW, [s16(cx - (wj >> 1)), s16(ty), s_]))
            else:
                lx = s16(rx)
                ty = s16(ry)
                kids.append(D.kid(DRAW, [s16(lx - wj), s16(ty), s_]))
            if j == 10:
                if sc.pak[port & 3] == 0:
                    s2 = 0x8019DE00
                else:
                    s2 = 0x8019DE40 + 0x20 * (ctrl10 + 1)
                kids.append(D.kid(DRAW, [s16(rx + 0x14), s16(ty), s2]))
            drawn += 1
            ry += 16
            if not (drawn < ncols):
                break
    kids.append(D.kid(DEPTH, [('f', bits(-1.0))]))
    return {'args': [blt], 'words': sc.w, 'kids': kids}
