# gen_cases_fe10_menudraw.py — cases of gamecore/frontend/fe10_menudraw.c (lane fedraw: the CHEATS /
# SELECT MODE / players-screen draw callbacks and the players screen's panel statics); exec'd by
# gen_cases_fe10.py with its globals (case, d, out).
#
# Base states: the load10 emulator dumps (main menu / after the CHEATS screen) and the front-end
# fixtures (SELECT MODE, players screen, main menu). The draws only read state: the designed
# perturbations set the screen's inputs (cursor, unlock bytes, item values, players, panel kinds and
# sub-states, row fades / alphas / kinds, car-list trees in free RDRAM 0x807E0000.., selection bytes).
import struct

MENU = '${DUMPS}/load10/emu/menu.bin.gz'
C06 = '${DUMPS}/load10/emu/c06_cheat.bin.gz'
V04 = '${DUMPS}/load10/emu/v04_cheat.bin.gz'


def F(v):
    return struct.unpack('>I', struct.pack('>f', v))[0]


# the text / display-list primitives fault in mipsi without a live RDP list: stubbed on both sides
# with their arguments logged (the call sequence + arguments are the compared behaviour); the
# screen-position 0x800A6244, sprintf 0x800B4360 and the overlay tests run as ROM code.
def DS(al=0x40, lh=2, gh=8, wd=0x30, nl=1):
    return ['800B65B4/0fx', '800B42F0/1', '800B74A0/1', '800B669C/2', '800B71A0:%X/2' % al, '800B7170:%X/2' % (al + 3),
            '800B71D4/3', '800B3F50:%X' % lh, '800B3F00:%X' % gh, '800ED66C/0fx', '800F6928/0fx', '800BEA3C/2',
            '800B39BC/5', '800BE9A0/4', '800BE078/6', '800ED764/1', '800B3FA4:%X/2' % wd, '800BDEBC:%X/2' % nl]


def md(fn, dump, args=None, pokes=None, stubs=None, note='', ds=None):
    case(fn, 'fx:track', args=args, pokes=pokes, stubs=DS(**(ds or {})) + (stubs or []), note=note)
    out[-1] = out[-1].replace(d('fx:track'), dump if dump.startswith('$') else d(dump), 1)


SPR = ['800B4360/5']           # sprintf logged (its buffer is a stack local: only the call shows format / values)
for dump in (MENU, C06, V04, 'fx:mode', 'fx:players', 'fx:mainmenu'):
    md('md_cheats', dump, args=[0], note='as captured')
    md('md_mode', dump, args=[0], note='as captured')
    md('md_players', dump, args=[0], note='as captured')
    for p in (0, 1):
        for fn in ('md_panel', 'md_wait', 'md_9088'):
            md(fn, dump, args=[p], note='as captured p %d' % p)
        md('md_name', dump, args=[p], note='as captured p %d' % p)

# ---- 0x803A5358 CHEATS draw -------------------------------------------------------------------
CUR, UNL, VAL, NUM = 0x803B3094, 0x8011648C, 0x801164A4, 0x801613AB
for cur in range(-1, 22):
    unl = [(UNL + i, 1, (i + cur) & 1) for i in range(21)]
    vals = [(VAL + 2 * i, 2, (i * 3 + cur) % 3 - (i == cur)) for i in range(21)]
    md('md_cheats', C06, args=[0x80400000], pokes=[(CUR, 4, cur), (NUM, 1, cur * 7)] + unl + vals,
       ds=dict(al=0x18000 + cur, lh=cur + 1), note='cursor %d' % cur)
for gh in (8, 0x11, 0x12, 0x13, 0x14, 0x20, -2):
    md('md_cheats', MENU, args=[0], ds=dict(gh=gh & 0xFFFFFFFF, al=0xFFFF8000), note='glyph height %d' % gh)
for unl in (0, 1, 0x80, -1):
    for cur in (0, 6, 12, 18):
        md('md_cheats', C06, args=[0], pokes=[(CUR, 4, cur)] + [(UNL + i, 1, unl) for i in range(21)], note='unlock %d cursor %d' % (unl, cur))
md('md_cheats', C06, args=[0], pokes=[(CUR, 4, 18), (NUM, 1, -5)], stubs=SPR, note='number item, sprintf logged')

# ---- 0x803A6B50 SELECT MODE draw ---------------------------------------------------------------
M3D, MCUR, MEN = 0x803B4634, 0x803B469C, 0x803B4679
MROW = lambda r: 0x803B42F4 + 0x40 * r
FADES = [0.0, 0.3, 0.3490658402442932, 0.5, 0.6981316804885864, 0.7, 1.5, 1.5707963705062866, 1.6, 2.4434609413146973,
         2.5, 2.7925267219543457, 2.8, 3.14]
for npl in (1, 2, 3, 4):
    for tdd in (0, 1):
        for cur in (0, 3, 6, 7):
            en = [(MEN + npl * 7 + i, 1, (i + cur) % 3 != 0) for i in range(7)]
            md('md_mode', 'fx:mode', args=[0], pokes=[(0x8014A108, 2, npl), (M3D, 4, tdd), (MCUR, 4, cur)] + en,
               ds=dict(lh=npl + 1, al=0x10000 + 0x20 * cur), stubs=SPR if cur == 3 else None,
               note='players %d 3d %d cursor %d' % (npl, tdd, cur))
for k in range(len(FADES)):
    fd = [(MROW(r), 4, 0) for r in range(7)] + [(MROW(r) + 8, 4, F(FADES[(k + 3 * r) % len(FADES)])) for r in range(7)]
    md('md_mode', 'fx:mode', args=[0], pokes=[(M3D, 4, 1), (0x8014A108, 2, 1)] + [(MEN + 7 + i, 1, 1) for i in range(7)] + fd,
       note='3d row fades %d' % k)
md('md_mode', 'fx:mode', args=[0], pokes=[(M3D, 4, 2)], note='3d flag 2')
md('md_mode', 'fx:mode', args=[0], pokes=[(M3D, 4, 1)] + [(MEN + 7 + i, 1, 0) for i in range(7)], note='no row enabled')

# ---- players screen ------------------------------------------------------------------------------
NPL, KIND, KP, ACT = 0x8014A108, 0x803BACE0, 0x803BAD80, 0x803BADB8
NAME, CLS, SEL = 0x803BADBC, 0x803BADC0, 0x803BADC8
BLK = lambda p: 0x803B470C + 0x580 * p
ROW = lambda p, r: BLK(p) + 0x40 * r
HEAD = lambda p: 0x803BAC80 + 4 * p


def rows(p, al=255, fade=0.0, kinds=None, which=range(14)):
    q = []
    for r in which:
        q += [(ROW(p, r) + 8, 4, F(fade)), (ROW(p, r) + 0x3C, 1, al)]
        if kinds is not None:
            q.append((ROW(p, r), 4, kinds[r % len(kinds)]))
    return q


def tree(base, recs, glob=None):
    """car-list nodes: cell -> record (+0 / +4 next cells, +8 model cell -> model, +0x10 id); recs = [(id, nxt0, nxt4)]
    with next indices (None = 0); returns pokes and the first cell address"""
    q = []
    cell = lambda i: base + 0x40 * i
    for i, (mid, n0, n4) in enumerate(recs):
        c = cell(i); r = c + 8; mc = c + 0x20; mo = c + 0x24
        q += [(c, 4, r), (r, 4, cell(n0) if n0 is not None else 0), (r + 4, 4, cell(n4) if n4 is not None else 0),
              (r + 8, 4, mc), (mc, 4, mo), (mo + 0x10, 1, mid)]
    return q, cell(0)


# kinds of every player (0x803A9EEC's jump table), with the statics run as ROM code
for npl in (1, 2, 3, 4):
    for ks in ([0, 1, 2, 3], [4, 5, 6, 7], [5, 6, 0, 1], [8, 0xFFFFFFFF, 2, 4], [1, 3, 5, 6]):
        md('md_players', 'fx:players', args=[0], pokes=[(NPL, 2, npl)] + [(KIND + 4 * i, 4, ks[i]) for i in range(4)],
           ds=dict(lh=npl, al=0x12340 + npl), note='players %d kinds %s' % (npl, ks))
md('md_players', 'fx:players', args=[0], pokes=[(NPL, 2, 0)], note='no players')
md('md_players', 'fx:players', args=[0], pokes=[(NPL, 2, 2), (KIND, 4, 5), (KIND + 4, 4, 6)], stubs=SPR, note='headers, sprintf logged')
md('md_players', 'fx:players', args=[0], pokes=[(NPL, 2, 2), (KIND, 4, 0), (KIND + 4, 4, 4)],
   stubs=['803A7B58', '803A87D4/0c', '803A8B74/0k', '803A9088'], note='statics stubbed, their player logged')

# panel 0x803A7B58 (s2 = p)
PL = 'fx:players'
for npl in (1, 2, 3, 4):
    for kp in (0, 1, 2, 3, 7, 10, 11, 12, 13, -1):
        p = (kp & 3) % npl
        md('md_panel', PL, args=[p], pokes=[(NPL, 2, npl), (KP + 4 * p, 4, kp), (ACT + p, 1, kp & 1)] + rows(p, kinds=[0, 7, 9, 3]),
           ds=dict(lh=3, al=0x8001 + kp), note='players %d sub-state %d' % (npl, kp))
for f in FADES:
    for al in (0, 1, 0x80, 0xFF):
        md('md_panel', PL, args=[0], pokes=rows(0, al=al, fade=f) + [(BLK(0) + 0x388, 4, F(f)), (BLK(0) + 0x3BC, 1, al)],
           note='fade %.3f alpha %d' % (f, al))
for b in range(-7, 3):
    for tab in (0, 1):
        md('md_panel', PL, args=[0], pokes=[(CLS, 1, b), (NAME, 1, 2), (0x803BAC68 + 8, 4, tab)] + rows(0, which=[2]),
           note='class %d unlock table %d' % (b, tab))
# rows 11 / 12 with other players in sub-state 3 / 4
for st in (0, 3, 4):
    for kp in (11, 12, 0):
        md('md_panel', PL, args=[0], pokes=[(NPL, 2, 2), (KIND + 4, 4, st), (KP, 4, kp)] + rows(0, which=[11, 12]),
           note='other sub-state %d, own %d' % (st, kp))
# rows 3..10: car-list tree walks (first list, then the global lists 0x8012E6E0 / 0x8012E6E4)
TB0, TG0, TG1 = 0x807E0000, 0x807E4000, 0x807E8000
for nm in (1, 5):
    for sel in (0, 3, 5, 10, 13):
        for shape in range(4):
            if shape == 0:   # chain via +4 and +0 alike, ids alternate
                q, c = tree(TB0, [((1 if i % 2 else nm), i + 1 if i < 7 else None, i + 1 if i < 7 else None) for i in range(8)])
            elif shape == 1:  # left / right differ
                q, c = tree(TB0, [(nm, 1, 2), (nm, 3, None), (nm, None, 4), (9, None, None), (nm, 5, 5), (nm, None, None)])
            elif shape == 2:  # no match in the first list
                q, c = tree(TB0, [(9, 1, 1), (9, None, None)])
            else:
                q, c = [], 0
            g0, c0 = tree(TG0, [(nm, i + 1 if i < 9 else None, i + 2 if i < 8 else None) for i in range(10)])
            g1, c1 = tree(TG1, [((nm if i % 3 else 9), i + 1 if i < 9 else None, i + 1 if i < 9 else None) for i in range(10)])
            for clsv in (0, 9):
                pk = q + g0 + g1 + [(HEAD(0), 4, c), (0x8012E6E0, 4, c0), (0x8012E6E4, 4, c1), (NAME, 1, nm), (CLS, 1, clsv),
                                    (KP, 4, sel), (ACT, 1, sel & 1)] + rows(0, which=range(3, 11))
                md('md_panel', PL, args=[0], pokes=pk, ds=dict(wd=0x50 + sel * 3), note='tree %d id %d sel %d class %d' % (shape, nm, sel, clsv))
                md('md_9088', PL, args=[0], pokes=pk + [(SEL, 1, sel)], ds=dict(wd=0x40 + sel),
                   note='tree %d id %d sel %d class %d' % (shape, nm, sel, clsv))
# the found object owned by another player (0x80395E24) / the lock bytes of 0x803A9088
q, c = tree(TB0, [(1, 1, 1), (1, 2, 2), (1, None, None)])
for npl in (1, 2, 3):
    for lk in (0, 1):
        pk = q + [(HEAD(0), 4, c), (NAME, 1, 1), (KP, 4, 4), (SEL, 1, 4), (NPL, 2, npl), (0x8014A118 + 0x4C + 0x48, 4, c + 0x40)] + \
            [(0x803BAD00 + r, 1, lk) for r in range(14)] + rows(0, which=range(3, 11))
        md('md_panel', PL, args=[0], pokes=pk, ds=dict(wd=0x7FFFFFFF), note='taken players %d' % npl)
        md('md_9088', PL, args=[0], pokes=pk, ds=dict(wd=0x10), note='taken players %d lock %d' % (npl, lk))
# row kinds and the scale (players)
for npl in (1, 2, 4):
    for kinds in ([7, 9, 0], [9, 7, 5], [0, 0, 7]):
        md('md_panel', PL, args=[0], pokes=[(NPL, 2, npl)] + rows(0, kinds=kinds), note='players %d kinds %s' % (npl, kinds))
        md('md_9088', PL, args=[0], pokes=[(NPL, 2, npl)] + rows(0, kinds=kinds), note='players %d kinds %s' % (npl, kinds))
md('md_panel', PL, args=[0], stubs=SPR, note='sprintf logged')

# wait panel 0x803A87D4 (s3 = p)
for npl in (1, 2, 3, 4):
    for p in range(npl):
        for ks in ([1, 1, 1, 1], [0, 1, 0, 1], [0, 0, 0, 0], [1, 0, 1, 1]):
            cars = [(0x8014A160 + 0x4C * i, 4, (0x807F0000 + 0x40 * i) if (i + p) & 1 else 0) for i in range(4)]
            md('md_wait', PL, args=[p], pokes=[(NPL, 2, npl)] + [(KIND + 4 * i, 4, ks[i]) for i in range(4)] + cars +
               [(0x807F0000 + 0x40 * i, 4, 0x807F1000 + 0x40 * i) for i in range(4)],
               ds=dict(wd=0x20 + p, lh=npl), note='players %d p %d kinds %s' % (npl, p, ks))
for wd in (0x7FFF, 0x18000, 3, 0xFFFFFFFF):
    md('md_wait', PL, args=[0], pokes=[(NPL, 2, 2), (KIND + 4, 4, 0)], ds=dict(wd=wd), note='width %X' % wd)
    md('md_wait', PL, args=[1], pokes=[(NPL, 2, 3), (KIND, 4, 0), (KIND + 8, 4, 1)], ds=dict(wd=wd, lh=wd & 0xF), note='width %X, 1 other' % wd)

# name entry 0x803A8B74 (p in the caller's sp+0)
for npl in (1, 2, 3, 4):
    for cur in (-4, -3, -2, -1, 0, 8, 9, 30, 53, 54):
        p = (cur & 3) % npl
        md('md_name', PL, args=[p], pokes=[(NPL, 2, npl), (0x803BACD0 + 2 * p, 2, cur)], ds=dict(al=0x10000 + (cur & 0xFF), lh=npl),
           note='players %d p %d cursor %d' % (npl, p, cur))

# 0x803A9088 (s2 = p): ghost (0x803BADCC) / record (0x803BADD4) / car list
for npl in (1, 2, 3):
    for flags in ((1, 0), (0, 1), (1, 1), (2, 1), (0, 2), (0, 0)):
        for sel in (0, 1, -1):
            p = npl - 1
            md('md_9088', PL, args=[p], pokes=[(NPL, 2, npl), (0x803BADCC + p, 1, flags[0]), (0x803BADD4 + p, 1, flags[1]),
                                               (0x803BADD0 + p, 1, sel)],
               ds=dict(nl=sel + 2, lh=3, al=0x10010), stubs=SPR if sel == 1 else None, note='players %d flags %s sel %d' % (npl, flags, sel))
for f in FADES:
    for al in (0, 0x80):
        md('md_9088', PL, args=[0], pokes=rows(0, al=al, fade=f), note='fade %.3f alpha %d' % (f, al))
for b in range(-7, 3):
    md('md_9088', PL, args=[0], pokes=[(CLS, 1, b), (SEL, 1, b & 1)] + rows(0, which=[1, 2]), note='class %d' % b)

# ---- designed against the open branch outcomes ---------------------------------------------------
md('md_players', 'fx:players', args=[0], pokes=[(NPL, 2, 1), (KIND, 4, 6)], note='1 player, kind 6')
md('md_players', 'fx:players', args=[0], pokes=[(NPL, 2, 3), (KIND, 4, 6), (KIND + 4, 4, 5), (KIND + 8, 4, 6)], note='3 players, kinds 6 5 6')
for act in (1, 0x80):
    md('md_panel', PL, args=[0], pokes=[(KP, 4, 0), (ACT, 1, act)] + rows(0, which=[0]), note='row 0 selected, active byte %X' % act)
# global-list node without a model cell (+8 = 0)
g0, c0 = tree(TG0, [(1, 1, 1), (1, 2, 2), (1, None, None)])
g0 += [(TG0 + 8 + 8, 4, 0)]
for fn in ('md_panel', 'md_9088'):
    md(fn, PL, args=[0], pokes=g0 + [(HEAD(0), 4, 0), (0x8012E6E0, 4, c0), (NAME, 1, 1), (CLS, 1, 0), (KP, 4, 0), (SEL, 1, 0)] +
       rows(0, which=range(3, 11)), note='global node without model')
md('md_wait', PL, args=[0], pokes=[(NPL, 2, 0)], note='no players')
for wd in (0x10000, 0x18000, 0x1FFFF):
    md('md_wait', PL, args=[0], pokes=[(NPL, 2, 2), (KIND + 4, 4, 0)], ds=dict(wd=wd), note='width %X' % wd)
for npl in (1, 2):
    for w58 in (-7, -8, 9):
        for flags in ((1, 0), (0, 1)):
            md('md_9088', PL, args=[npl - 1], pokes=[(NPL, 2, npl), (0x803BADCC + npl - 1, 1, flags[0]), (0x803BADD4 + npl - 1, 1, flags[1]),
                                                     (0x803B5D50 + npl * 0x60 + (npl - 1) * 0x18 - 0x58, 4, w58)],
               note='players %d flags %s record width %d' % (npl, flags, w58))
q, c = tree(TB0, [(1, 1, 1), (1, 2, 2), (1, None, None)])
for wd in (0x100, 0x10000, 0xFFFFFFFF):
    md('md_9088', PL, args=[0], pokes=q + [(HEAD(0), 4, c), (NAME, 1, 1), (SEL, 1, 3)] + rows(0, which=range(3, 11)), ds=dict(wd=wd),
       note='car text width %X' % wd)

# ---- designed against the mutation survivors -----------------------------------------------------
# synthetic language tables (T+0x1C base index, T+0x20 u16 ids, T+0x24 string pointers): every item
# its own id and string, so a wrong index shows in the printed pointers
LT, LS, ST = 0x807E0000, 0x807E0100, 0x807E1000
TBL = [(LT, 2, 3)] + [(LS + 2 * (3 + i), 2, 2 * i + 1) for i in range(21)] + [(ST + 4 * k, 4, 0x80500000 + k) for k in range(64)]
for cur in (0, 5, 12, 18, 20):
    md('md_cheats', C06, args=[0], pokes=TBL + [(0x8017A4FC, 4, LT), (0x8017A500, 4, LS), (0x8017A504, 4, ST), (CUR, 4, cur)] +
       [(VAL + 2 * i, 2, i % 2) for i in range(21)], note='synthetic tables cursor %d' % cur)
# player 1 (p = 1, 2 players): the per-player addresses
for fn in ('md_panel', 'md_9088'):
    for kp in (0, 1, 4, 11):
        q, c = tree(TB0, [(3, 1, 1), (3, 2, 2), (3, None, None)])
        md(fn, PL, args=[1], pokes=q + [(NPL, 2, 2), (HEAD(1), 4, c), (NAME + 1, 1, 3), (CLS + 1, 1, -2), (KP + 4, 4, kp), (SEL + 1, 1, kp),
                                        (ACT + 1, 1, 1), (0x803BAC68 + 12, 4, 1), (0x803BAD00 + 14 + 5, 1, 1), (0x803BAC08 + 4, 4, 0x4444)] +
           rows(1, kinds=[7, 9, 0]), note='p 1 sub-state %d' % kp)
for p in (1, 2):
    md('md_wait', PL, args=[p], pokes=[(NPL, 2, 3), (0x803BAC08 + 4 * p, 4, 0x5555 + p), (0x8014A160 + 0x4C * p, 4, 0x807F0000),
                                       (0x807F0000, 4, 0x807F1000)], ds=dict(wd=0x10000), note='p %d frame box, own car' % p)
    md('md_name', PL, args=[p], pokes=[(NPL, 2, 3), (0x803BAC08 + 4 * p, 4, 0x6666 + p)], note='p %d frame box' % p)
# the 3-D mode rows at the shadow threshold itself; panel / 9088 row fades at f30
md('md_mode', 'fx:mode', args=[0], pokes=[(M3D, 4, 1)] + [(MROW(r) + 8, 4, F(1.5707963705062866)) for r in range(7)], note='fade = shadow threshold')
for fn in ('md_panel', 'md_9088'):
    md(fn, PL, args=[0], pokes=rows(0, fade=1.5707963705062866) + [(BLK(0) + 0x388, 4, F(1.5707963705062866)), (BLK(0) + 0x3BC, 1, 9)],
       note='fade = shadow threshold')
md('md_mode', 'fx:mode', args=[0], pokes=[(M3D, 4, 1), (MCUR, 4, 0x100)], note='cursor word high byte')
