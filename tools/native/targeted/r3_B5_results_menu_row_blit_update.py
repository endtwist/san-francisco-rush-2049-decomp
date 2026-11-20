"""Seeds for results_menu_row_blit_update (0x800FF724), which no recorded session calls. The entry is a blit (blits + 64 * k: x +14, y +16, state +18,
height +22, alpha +24, hide +26, selector +44), the results scroll position, the player record (the port byte at +1), the row enable bytes
(0x80149DA8), the control kinds (0x8013C068), the per-player byte at 0x8015418C, the player count, the column count, the projection flag
(0x80154618) and the callee log the function is expected to make (UpdateBlit, RenameBlit, title_pos_calc with the two halfwords it leaves in the
frame, stat_race_update). Entry only: the reference records the result (seed_cases.py). The model below only tells which callee calls to declare.

    seed_cases.py --cases C --ref-tree T --fn 0x800FF724 --spec r3_B5_results_menu_row_blit_update.py
"""
import itertools
import struct

TEMPLATE = {'addr': 0x800FF724, 'sym': b'', 'ret': 'i', 'sp': 0x8081A000}
FRAME = ((0x8081A000 - 8) & ~7)
BLITS = 0x80146210
SCROLL = 0x8014A100
PLAYERS = 0x8014A118
ENABLE = 0x80149DA8
KINDS = 0x8013C068
HOLD = 0x8015418C
NPLAYERS = 0x80151AD0
NCOLS_WORD = 0x8014A108
PROJ = 0x80154618
ROWS = 0x80111998
LAYOUT = 0x80113E84
SCALE = 0x80112A9C
DEPTH = 0x80112AB0
STATTAB = 0x8011407C
STAT0 = 0x801140E8
UPDATE = 0x80094EC8
RENAME = 0x800EF5B0
TPC = 0x800A6244
STATUPD = 0x800FE5B0
M32 = 0xFFFFFFFF


def fb(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


class Mem:
    """byte-addressed entry words"""

    def __init__(self):
        self.b = {}

    def u8(self, a, v):
        self.b[a] = v & 0xFF

    def u16(self, a, v):
        self.u8(a, v >> 8)
        self.u8(a + 1, v)

    def u32(self, a, v):
        self.u16(a, v >> 16)
        self.u16(a + 2, v)

    def words(self):
        w = {}
        for a, v in self.b.items():
            wa = a & ~3
            w.setdefault(wa, 0)
            w[wa] |= v << (24 - 8 * (a & 3))
        return w


def build(player, count, stat, shown, last_kind, scroll, port, flags, kind_row, hold, nplayers, ncols, proj, alpha_row, hide, height, row_alpha_sel):
    m = Mem()
    k = (player + count) & 7
    blit = BLITS + 64 * k
    sel = (count & 15) | (stat << 4) | (shown << 8) | (player << 12) | (((last_kind + 1) & 255) << 16)
    m.u32(blit + 44, sel)
    m.u8(blit + 26, hide)
    m.u16(blit + 22, height)
    m.u16(blit + 14, 0x1111)
    m.u16(blit + 16, 0x2222)
    m.u16(blit + 18, 0x3333)
    m.u8(blit + 24, row_alpha_sel)
    m.u16(SCROLL + 2 * player, scroll)
    m.u8(PLAYERS + 76 * player + 1, port)
    m.u16(NPLAYERS, nplayers)
    m.u16(NCOLS_WORD + 2, ncols)
    m.u32(PROJ + 4 * player, proj)
    m.u32(SCALE, fb(1.0))
    m.u32(DEPTH, fb(300.0))
    m.u32(STAT0, 0x55AA)
    for i in range(27):
        m.u32(STATTAB + 4 * i, 0x100 + i)
    for r in range(10):
        m.u8(ENABLE + 10 * player + r, flags[r])
        m.u8(KINDS + 10 * port + r, kind_row[r])
    for p in range(4):
        m.u8(HOLD + p, hold[p])
    for r in range(17):
        m.u8(ROWS + 1088 * player + 64 * r + 60, alpha_row[r])
    for n in (1, 2, 3, 4):
        for p in range(4):
            m.u32(LAYOUT + 96 * n + 24 * p, 40 + p)
            m.u32(LAYOUT + 96 * n + 24 * p + 12, 60 + p)
    return blit, m


def model(D, blit, m, player, count, stat, shown, last_kind, scroll, port, flags, kind_row, hold, nplayers, ncols, proj, alpha_row, hide, height, xy):
    """the callee calls the function makes for these inputs"""
    kids = []
    row = scroll + count - 1
    seen = 0
    ps = 0
    if count > 0:
        while True:
            if scroll + ps == 8:
                row += 1
            else:
                seen += 1
            ps += 1
            if not seen < count:
                break
    # the original's expression, step by step
    want = 1 if port == 5 else 0
    if want == 0:
        go = False
        if stat == 0:
            go = True
        else:
            flag = flags[row] if 0 <= row < 10 else 0
            want = 1 if flag == 0 else 0
            go = want == 0
        if go:
            want = 1 if not (row < 10) else 0
            if want == 0:
                want = 1 if hold[player] == 0 else 0
                if want == 0:
                    want = 1 if ncols < count else 0
    cur = hide
    if want != cur:
        kids.append(D.kid(UPDATE, [blit]))
        cur = want
    if cur != 0:
        return kids
    rowaddr = ROWS + 1088 * player + 64 * row + 48
    view = 0x80150B70 + 152 * player

    def tpc():
        k = D.kid(TPC, [player, rowaddr, view, 0, FRAME], 0, [(FRAME, ((xy[0] & 0xFFFF) << 16) | (xy[1] & 0xFFFF))])
        return k
    sel_alpha = None
    if shown != 0:
        if nplayers >= 2:
            kids.append(D.kid(RENAME, [blit, 0x80120234, 0]))
        if proj != 0:
            kids.append(tpc())
            sel_alpha = alpha_row[row]
        kids.append(D.kid(UPDATE, [blit]))
        if stat != 0:
            kids.append(D.kid(STATUPD, [blit, 0x55AA, height, height]))
    if proj != 0:
        kids.append(tpc())
        a = alpha_row[row]
        a = 254 if a >= 255 else a
        z = 1 if a == 0 else 0
        if z != cur:
            kids.append(D.kid(UPDATE, [blit]))
            cur = z
        if cur != 0:
            return kids
        kids.append(D.kid(UPDATE, [blit]))
    else:
        kids.append(D.kid(UPDATE, [blit]))
    if stat == 0:
        kind = kind_row[row] if 0 <= row < 10 else 0
        kind = kind - 256 if kind > 127 else kind
        last = last_kind
        if last != kind:
            last = kind
            nxt = kind + 1
            if last == 25 and row in (0, 1):
                last = nxt
            if 0 <= last < 27:
                kids.append(D.kid(STATUPD, [blit, 0x100 + last, height, height]))
            else:
                return None
    return kids


def seeds(D):
    out = []
    flags_sets = [[0] * 10, [1] * 10, [0, 1, 0, 1, 0, 1, 0, 1, 0, 1], [1, 0, 1, 0, 1, 0, 1, 0, 1, 0]]
    kinds_sets = [[0, 1, 2, 3, 4, 5, 6, 7, 8, 9], [25] * 10, [24, 25, 26, 25, 3, 4, 25, 25, 1, 0], [255] * 10]
    alphas = [[0] * 17, [255] * 17, [7] * 17, [0, 255, 7, 0, 255, 7, 0, 255, 7, 0, 255, 7, 0, 255, 7, 0, 255]]
    n = 0
    for player in (0, 1, 3):
        for count in (1, 2, 5, 9):
            for stat in (0, 1):
                for shown in (0, 1):
                    for scroll in (0, 3, 7):
                        for port in (0, 2, 5):
                            for nplayers in (1, 2):
                                for proj in (0, 1):
                                    n += 1
                                    flags = flags_sets[n % 4]
                                    kinds = kinds_sets[(n // 3) % 4]
                                    alpha = alphas[(n // 5) % 4]
                                    hold = [0, 1, n & 1, 1 - (n & 1)]
                                    ncols = (n % 12) + 1
                                    last_kind = (-1, 3, 25, 0, 24)[n % 5]
                                    hide = (n >> 1) & 1
                                    height = (12, 20)[n & 1]
                                    sel_alpha = (0, 254, 9)[n % 3]
                                    xy = (100 + n % 7, 50 + n % 5)
                                    args = (player, count, stat, shown, last_kind, scroll, port, flags, kinds, hold, nplayers, ncols, proj, alpha, hide, height, sel_alpha)
                                    blit, m = build(*args)
                                    kids = model(D, blit, m, *(args[:16]), xy)
                                    if kids is None:
                                        continue
                                    out.append({'args': [blit], 'words': m.words(), 'kids': kids})
    return out
