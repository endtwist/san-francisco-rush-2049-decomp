"""Seeds for options_menu_setup (0x800DABDC): the paths the one recorded call does not take (the 22 sessions open the screen once, with the 3D rows). Entry only (seed_cases.py);
the reference records the result.

Words the call reads: the 14 row enables (0x80116D14), the game state word (0x801174B4: the 3D rows when a bit of 0x7C...7E is set, else the plain list), the pad index of player 0
(0x8015690C) and that pad's connected byte (0x80156CF0 + 16 * pad), the row scene nodes (word +4 of the 32 row records at 0x8011650C: -1 makes the call create the node), the language
byte, the row kinds and the three float constants. The callee log is what the original makes, with text_line_height answering `line` and the nodes answering fixed numbers."""
import struct

LOCK = 0x801461D0
ENABLES = 0x80116D14
GSTATE = 0x801174B4
PAD_IDX = 0x8015690C
PADS = 0x80156CF0
ROWS = 0x8011650C
LANG = 0x80140BDC
SYNC = 0x80117428
STACK = 0x8081A000

TEMPLATE = {'addr': 0x800DABDC, 'sym': b'options_menu_setup', 'ret': 'v', 'sp': 0x8081A690}

RECV, SEND, FONT, TLH, TITLE = 0x80007270, 0x800075E0, 0x800B4200, 0x800B3F50, 0x800DA174
QUADS, MEMCPY, TILT, SCALE = 0x800B8374, 0x80007C68, 0x800B5898, 0x8008B32C
FIND, TEXSET, CREATE, FINDREC = 0x800B24EC, 0x8008D870, 0x8008E26C, 0x80092E2C
RESET, MBLIT, CLEAR, BOX = 0x800B82C8, 0x800B37E8, 0x800B6138, 0x800B3B4C
IDENT = 0x8011418C
KIND_F = 102


def div(a, b):
    q = abs(a) // abs(b)
    return q if (a < 0) == (b < 0) else -q


def f32(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


def seed(D, enabled, line, mask, pad, connected, handles=None, lang=1, kinds=None):
    w = {}
    for k, e in enumerate(enabled):
        w[ENABLES + 4 * k] = e
    w[GSTATE] = mask
    w[PAD_IDX] = pad
    w[PADS + 16 * pad] = (1 if connected else 0) << 24
    w[LANG] = lang << 24
    handles = handles if handles is not None else [-1] * 32
    kinds = kinds if kinds is not None else [i % 9 for i in range(32)]
    for i in range(32):
        w[ROWS + 64 * i] = kinds[i]
        w[ROWS + 64 * i + 4] = handles[i] & 0xFFFFFFFF
    w[0x80124238], w[0x8012423C], w[0x80124240], w[0x80124244] = f32(1.0), f32(2.0), f32(3.0), f32(4.0)
    w[0x80116DAC] = 0x55
    kids = []
    K = D.kid
    kids += [K(RECV, [LOCK, 0, 1]), K(FONT, [13]), K(SEND, [LOCK, 0, 0]), K(TLH, [], line)]
    t4 = 210 - line * 2
    kids += [K(RECV, [LOCK, 0, 1]), K(FONT, [11]), K(SEND, [LOCK, 0, 0]), K(TLH, [], line)]
    t42 = t4 - line
    row_count = sum(1 for e in enabled[:14] if e)
    kids += [K(TLH, [0], line)]
    if row_count < div(t42, line):
        visible = row_count
    else:
        kids += [K(TLH, [], line)]
        visible = div(t42, line)
    if mask & 2080636926:
        kids += [K(QUADS, [ENABLES, 0], 0)]
        for i in range(32):
            if handles[i] == -1:
                kids += [K(MEMCPY, [ROWS + 64 * i + 12, IDENT, 36], 0)]
                kids += [K(FINDREC, [0, 0, (lang - 1) & 0xFFFFFFFF, 1], 100 + i)]
                kids += [K(CREATE, [100 + i, ROWS + 64 * i + 12, 0xFFFFFFFF, 270336 if kinds[i] in (0, 1, 2) else 0], 7 + i)]

        def tex(idx):
            return [K(FIND, [{28: 0x8012102C, 29: 0x80121034, 31: 0x80121038}[idx], STACK, 0, (lang - 1) & 0xFFFFFFFF, 1], 0x77), K(TEXSET, [handles[idx] & 0xFFFF if handles[idx] != -1 else 7 + idx, 0x77, 0xFFFFFFFF])]
        kids += tex(28)
        kids += tex(29)
        for r in (29, 30, 31):
            kids += [K(MEMCPY, [ROWS + 64 * r + 12, IDENT, 36], 0)]
            t = K(TILT, [ROWS + 64 * r + 12])
            t['args'] = [(KIND_F, f32(1.0)), (105, ROWS + 64 * r + 12)]
            kids += [t]
            if r == 29:
                kids += [K(SCALE, [ROWS + 64 * 29 + 12, ROWS + 64 * 29 + 12, 0x3F000000])]
            if r == 30:
                kids += tex(31)
        kids += [K(RESET, []), K(MBLIT, [0, 0, 0x80116D4C, 1], 0x33), K(CLEAR, [0])]
    else:
        kids += [K(RECV, [LOCK, 0, 1]), K(FONT, [13]), K(SEND, [LOCK, 0, 0]), K(TITLE, [], 0)]
        kids += [K(TLH, [], line)]
        s43 = ((line * 2 + 10) + 0x8000) % 0x10000 - 0x8000
        kids += [K(RECV, [LOCK, 0, 1]), K(FONT, [11]), K(SEND, [LOCK, 0, 0]), K(TLH, [], line)]
        kids += [K(BOX, [40, s43 - 4, 280, line * visible + s43 + 4, 176, 0, 0, 0], 0x21)]
        kids += [K(MBLIT, [0, 0, 0x80116D70, 1], 0x34), K(CLEAR, [0])]
    return {'args': [], 'words': w, 'kids': kids}


def seeds(D):
    S = lambda *a, **k: seed(D, *a, **k)
    one = [1] * 14
    out = [
        S(one, 16, 0, 0, True),                                   # the plain list, pad connected
        S(one, 16, 0, 2, False),                                  # pad not connected, pad 2
        S([0, 0, 1, 1, 0, 1, 0, 1, 1, 1, 0, 1, 1, 1], 12, 0, 1, True),      # first rows disabled: the cursor moves on
        S([0] * 13 + [1], 8, 0, 3, True),                         # only the last row enabled
        S([1] + [0] * 13, 40, 0, 0, True),                        # a tall line: the visible rows are fewer than the enabled ones? (row_count 1)
        S(one, 60, 0, 0, True),                                   # visible rows bounded by the screen
        S(one, 1, 0, 0, True),                                    # a short line: all rows visible
        S(one, 16, 0x7E, 0, True, handles=[5] * 32),              # the 3D rows with every node existing
        S([0, 1] + [1] * 12, 16, 2, 0, True, handles=[5 + i for i in range(32)]),
        S([0, 0, 0, 1] + [0] * 10, 16, 0x1000000, 0, True, handles=[-1] + [9] * 31),   # one node to create
        S(one, 16, 0x40000000, 0, True, handles=[-1, 3, -1] + [4] * 29, kinds=[2, 0, 1] + [5] * 29),
        S(one, 16, 0x7E, 0, True, handles=[0x10000 + 7] * 32),    # nodes above 16 bits: the halfword of the handle
    ]
    return out
