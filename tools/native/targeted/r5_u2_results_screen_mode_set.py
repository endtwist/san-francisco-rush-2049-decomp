"""Seeds for results_screen_mode_set (0x800F1210). The current mode (0x80140B20) and the new mode 0..6 (6 is no mode: only the stored mode and the blit), the
looping blit handle (0x801148CC) present or not, the box handles of every mode set or clear (per-player boxes 0x80149418 for 1 and 3, 0x80146208 for 2, the
menu boxes 0x80149798 for 4, the title boxes 0x80149778 for 5), the human count (0..4) and the player count (1..4: a row of the rectangle table 0x801148E8),
the game mode (2 or not: the table selector of mode 5 and the tick of its last call), and the language string table the title of modes 4 and 5 reads. The
callee log is what the original makes: RemoveBlit, ui_box_release per handle, results_boxes_free, ui_box_create with the rectangle, the lock around
text_font_set, text_width, text_line_height, viScheduleTick (float argument), ghost_record_match for the four ghosts, results_standings_text, NewMultiBlit.
Entry only; the reference records the result (seed_cases.py)."""
import struct
import r5_u2_ghost_lib as L

TEMPLATE = {'addr': 0x800F1210, 'sym': b'results_screen_mode_set', 'ret': 'v', 'sp': 0x8081A000}

CUR, SND, NUMH, NPL, GM = 0x80140B20, 0x801148CC, 0x8014A108, 0x80151AD0, 0x8014A110
BOXES, BOX2, TITLES, MENUS = 0x80149418, 0x80146208, 0x80149778, 0x80149798
RECTS, KIND, GHOST, ROW, TICKS = 0x801148E8, 0x801148D0, 0x801460C0, 0x80144DA0, 0x801148A8
LANG = 0x8017A4E0
LANG_DATA = 0x8019D500
TEXT_LOCK = 0x801461D0
REMOVE_BLIT, RELEASE, BOXES_FREE, BOX_CREATE = 0x800B358C, 0x800DC720, 0x800F1114, 0x800B3B4C
FONT_SET, WIDTH, HEIGHT, TICK, MATCH, STANDINGS, MULTI = 0x800B4200, 0x800B3FA4, 0x800B3F50, 0x800014F0, 0x800F0F44, 0x800F0914, 0x800B37E8


def f32(x):
    return ('f', struct.unpack('>I', struct.pack('>f', x))[0])


class Scene:
    def __init__(self, D):
        self.D = D
        self.m = L.Mem()
        self.kids = []
        self.n = 0

    def kid(self, addr, args=(), ret=0, chg=None):
        self.kids.append(L.kid(self.D, addr, args, ret, chg))

    def box(self, x, y, r, b, colour=0xB0):
        self.n += 1
        h = 0x80500000 + 0x40 * self.n
        self.kid(BOX_CREATE, [x, y, r, b, colour, 0, 0, 0], h)
        return h

    def font(self, size):
        self.kid(L.RECV, [TEXT_LOCK, 0, 1])
        self.kid(FONT_SET, [size], 0)
        self.kid(L.SEND, [TEXT_LOCK, 0, 0])


def scene(D, cur, mode, snd, humans, nplayers, gmode, boxes, rect_seed=0, kind_row=1, strings_k=3, width=0x60, height=0x0E):
    s = Scene(D)
    m = s.m
    m.put(CUR, cur)
    m.put(SND, 0x80400000 if snd else 0)
    m.half(NUMH, humans)
    m.half(NPL, nplayers)
    m.put(GM, gmode)
    # handles: boxes = dict name -> list of present flags
    for i in range(4):
        m.put(BOXES + 4 * i, 0x80510000 + 0x10 * i if boxes.get('p', [0] * 4)[i] else 0)
    m.put(BOX2, 0x80520000 if boxes.get('s') else 0)
    for i in range(2):
        m.put(TITLES + 4 * i, 0x80530000 + 0x10 * i if boxes.get('t', [0, 0])[i] else 0)
    for i in range(3):
        m.put(MENUS + 4 * i, 0x80540000 + 0x10 * i if boxes.get('m', [0, 0, 0])[i] else 0)
    # the rectangle table: 16 records of 12 bytes
    for r in range(16):
        base = RECTS + 12 * r
        m.half(base, 10 + 3 * r + rect_seed)
        m.half(base + 2, 20 + 5 * r)
        m.half(base + 4, 100 + 7 * r)
        m.half(base + 6, 50 + 2 * r + rect_seed)
    # the language tables (mode 5 title): header +0x36 halfword, strings table entry (kind) -> the string object
    m.put(LANG + 0xC, LANG_DATA)
    m.put(LANG + 0x10, LANG_DATA + 0x100)
    m.half(LANG_DATA + 0x36, strings_k)
    for kd in range(3):
        m.put(LANG_DATA + 0x100 + strings_k * 4 + 4 * kd, 0x80121000 + 0x20 * kd)
    kids = s.kids
    if mode == cur:
        return {'args': [mode], 'words': dict(m.w), 'kids': kids}
    if snd:
        s.kid(REMOVE_BLIT, [0x80400000])
    # tear down the old mode
    c = cur
    if c in (1, 3):
        for i in range(humans if humans <= 4 else 4):
            if boxes.get('p', [0] * 4)[i]:
                s.kid(RELEASE, [0x80510000 + 0x10 * i])
    elif c == 2:
        if boxes.get('s'):
            s.kid(RELEASE, [0x80520000])
    elif c == 4:
        for i in range(3):
            if boxes.get('m', [0, 0, 0])[i]:
                s.kid(RELEASE, [0x80540000 + 0x10 * i])
    elif c == 5:
        for i in range(2):
            if boxes.get('t', [0, 0])[i]:
                s.kid(RELEASE, [0x80530000 + 0x10 * i])
    shown = mode
    if mode == 0:
        s.kid(BOXES_FREE, [], 0)
        shown = 0
    elif mode in (1, 3):
        have = list(boxes.get('p', [0] * 4)) if c not in (1, 3) else [0] * 4
        for i in range(humans):
            if have[i]:
                continue
            r = RECTS + 12 * ((nplayers - 1) * 4 + i)
            x, y, w, h = 10 + 3 * ((nplayers - 1) * 4 + i) + rect_seed, 20 + 5 * ((nplayers - 1) * 4 + i), 100 + 7 * ((nplayers - 1) * 4 + i), 50 + 2 * ((nplayers - 1) * 4 + i) + rect_seed
            s.box(x, y, w + x, h + y)
        s.kid(TICK, [f32(600.0)])
    elif mode == 2:
        s.box(0x53, 0x46, 0xED, 0x88, 0xC0)
        s.kid(TICK, [f32(600.0)])
    elif mode == 4:
        have = [0, 0, 0] if c == 4 else list(boxes.get('m', [0, 0, 0]))
        if not have[0]:
            s.font(0xD)
            s.kid(WIDTH, [0x80120600, 0xFFFFFFFF], width)
            s.kid(HEIGHT, [], height)
            half = int(width / 2)
            s.box(0x98 - half, 6, half + 0xA8, height + 0xE)
        if not have[1]:
            s.font(0xA)
            s.kid(HEIGHT, [], height)
            s.box(0x5B, 0x33, 0xE5, height * 3 + 0x3B)
        if not have[2]:
            s.font(0xA)
            s.kid(HEIGHT, [], height)
            s.box(0x5B, 0x6A, 0xE5, height * 5 + 0x72)
        s.kid(TICK, [f32(600.0)])
        for k in range(4):
            s.kid(MATCH, [k])
    elif mode == 5:
        kind = 2 if gmode == 2 else 0
        s.kid(STANDINGS, [])
        have = [0, 0] if c == 5 else list(boxes.get('t', [0, 0]))
        if not have[0]:
            s.font(0xD)
            s.kid(WIDTH, [0x80121000 + 0x20 * kind, 0xFFFFFFFF], width)
            s.kid(HEIGHT, [], height)
            half = int(width / 2)
            s.box(0x98 - half, 6, half + 0xA8, height + 0xE)
        if not have[1]:
            s.box(8, 0x4B, 0x138, 0xC8)
        s.kid(TICK, [f32(30.0 if gmode == 2 else 15.0)])
    if shown != 0:
        s.kid(MULTI, [0, 0, TICKS, 1], 0x80450000 + 8 * mode)
    return {'args': [mode], 'words': dict(m.w), 'kids': kids}


def seeds(D):
    out = []
    n = 0
    for cur in range(0, 7):
        for mode in range(0, 7):
            if cur == mode and cur not in (0, 3):
                pass
            for snd in (0, 1):
                for humans in (0, 1, 3, 4):
                    for npl in (1, 2, 4):
                        for gmode in (0, 2):
                            n += 1
                            if n % 3 and not (humans in (1, 4) and npl in (1, 4)):
                                continue
                            allp = {'p': [1, 0, 1, 1], 's': 1, 't': [1, 0], 'm': [1, 1, 0]}
                            nop = {'p': [0] * 4, 's': 0, 't': [0, 0], 'm': [0, 0, 0]}
                            for boxes in (allp, nop):
                                out.append(scene(D, cur, mode, snd, humans, npl, gmode, boxes, rect_seed=n % 5, width=0x40 + 3 * (n % 11), height=0x0E + (n % 3)))
    return out
