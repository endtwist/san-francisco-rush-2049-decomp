# gen_cases_fe10_plydraw.py — cases of the players-screen draw 0x80394DD8
# (gamecore/frontend/fe10_plydraw.c); exec'd by gen_cases_fe10.py with its
# globals (case, d, out). The player index is the low byte of the caller's
# outgoing word sp+0 (target argregs "sp+0": args=WORD).
#
# Base states: the players-screen emulator dumps (players screen live, state
# 0x20, player 1 drawn, sub-state 0): gamecore/frontend/fixtures/players.bin.gz,
# dumps/m64ctl/fr_1200.bin, menu_dl_p1.bin. Every callee (model show / hide,
# transforms, text objects, colour) runs as ROM code unless noted.
PD_DUMPS = ['fx:players', 'fr_1200', 'menu_dl_p1']
PD_DRAWN, PD_SUB, PD_SNAP, PD_SPB, PD_SPR = 0x803BA868, 0x803BACE0, 0x803BA888, 0x803BA8A0, 0x803BA8F8
PD_ROWS, PD_NROWS, PD_CUR, PD_CONF, PD_C4 = 0x803BAD40, 0x803BAD78, 0x803BAD80, 0x803BADB8, 0x803BADC8
PD_D4, PD_CC = 0x803BADD4, 0x803BADCC
PD_B = lambda p: 0x803B470C + 0x580 * p
PD_E = lambda p, k: PD_B(p) + 0x40 * k


def pd(dump, p=0, pokes=None, stubs=None, note='', word=None):
    case('plydraw', dump, args=[p if word is None else word], pokes=pokes, stubs=stubs, note=note)


def fbits(x):
    import struct
    return struct.unpack('>I', struct.pack('>f', x))[0]


for dm in PD_DUMPS:
    pd(dm, note='as captured, player 1')
    pd(dm, p=1, note='player 2 not drawn')

# ---- sub-states (the early show / hide loops and the list) --------------------------------------
for sub in range(9):
    pd('fx:players', pokes=[(PD_SUB, 4, sub)], note='sub-state %d' % sub)
pd('fx:players', pokes=[(PD_SUB, 4, 0xFFFFFFFF)], note='sub-state -1')
for d4 in (0, 1, 2, -1):
    for cc in (0, 1, 2):
        pd('fx:players', pokes=[(PD_SUB, 4, 4), (PD_D4, 1, d4), (PD_CC, 1, cc), (PD_C4, 1, 2)], note='sub 4 D4 %d CC %d' % (d4, cc))
# player index: the low byte of the word only (signed)
for w in (0x12345600, 0xFFFFFF00, 0x00000100):
    pd('fx:players', word=w, note='word %X: player 0' % w)
for p in (1, 2, 3):
    for sub in (0, 1, 3, 5):
        pk = [(PD_DRAWN + 4 * p, 4, 1), (PD_SUB + 4 * p, 4, sub), (PD_NROWS + p, 1, 4)]
        pk += [(PD_E(p, k) + 4, 4, k) for k in range(22)] + [(PD_ROWS + 14 * p + i, 1, 1) for i in range(3)]
        pd('fx:players', p=p, pokes=pk, note='player %d sub %d' % (p, sub))

# ---- the cursor row / count (sub 0: word 0x803BAD80; sub 4: byte 0x803BADC8) ---------------------
ROWSET = [(PD_ROWS + i, 1, v) for i, v in enumerate([1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 0, 1])]
for cur in (0, 1, 2, 3, 4, 5, 7, 10, 11, 12, 13, 14, -1):
    for conf in (0, 1):
        pd('fx:players', pokes=ROWSET + [(PD_CUR, 4, cur), (PD_CONF, 1, conf), (PD_NROWS, 1, 12)], note='cursor %d confirmed %d' % (cur, conf))
for c4 in (0, 1, 3, 13, -2):
    pd('fx:players', pokes=ROWSET + [(PD_SUB, 4, 4), (PD_C4, 1, c4), (PD_NROWS, 1, 12)], note='sub 4 cursor %d' % c4)
# rows shown count edge (f2 = rows - 1: 0 / negative / many)
for nr in (0, 1, 2, 14, 0x80):
    pd('fx:players', pokes=ROWSET + [(PD_NROWS, 1, nr), (PD_CUR, 4, 3)], note='rows %d' % nr)

# ---- highlights, snap, follow speeds, frame time ------------------------------------------------
HI = (0.0, 0.5, 1.0, 1.5, 3.0, -0.5, 100.0)
for h in HI:
    for snap in (0, 1):
        pk = ROWSET + [(PD_CUR, 4, 2), (PD_SNAP, 4, snap), (PD_NROWS, 1, 12)]
        pk += [(PD_E(0, k) + 8, 4, fbits(h)) for k in range(14)] + [(PD_B(0) + 0x388, 4, fbits(h))]
        pd('fx:players', pokes=pk, note='highlights %g snap %d' % (h, snap))
        pk2 = pk + [(PD_CONF, 1, 1)]
        pd('fx:players', pokes=pk2, note='highlights %g snap %d confirmed' % (h, snap))
for dt in (0.0, 0.0166, 0.1, 1.0, 5.0):
    pk = ROWSET + [(0x8002EB94, 4, fbits(dt)), (PD_CUR, 4, 4), (PD_NROWS, 1, 12)]
    pd('fx:players', pokes=pk, note='frame time %g' % dt)
    for sb in (0.0, 1.0, 50.0, 1000.0):
        pd('fx:players', pokes=pk + [(PD_SPB, 4, fbits(sb)), (PD_SPR, 4, fbits(sb))], note='frame time %g speeds %g' % (dt, sb))
# block / row positions far from the target (both directions)
for y in (-500.0, -50.0, 0.0, 50.0, 500.0, 1e6):
    pk = ROWSET + [(PD_B(0) + 0x474, 4, fbits(y)), (PD_NROWS, 1, 12), (PD_CUR, 4, 3)]
    pk += [(PD_E(0, k) + 0x34, 4, fbits(y + 7 * k)) for k in range(14)]
    for sb in (0.0, 30.0, 1e5):
        pd('fx:players', pokes=pk + [(PD_SPB, 4, fbits(sb)), (PD_SPR, 4, fbits(sb))], note='y %g speed %g' % (y, sb))
# spin angle around the wrap step
for a in (0.0, 3.0, 6.3, 7.0, 100.0, -1.0):
    pd('fx:players', pokes=[(PD_B(0) + 0x448, 4, fbits(a))], note='spin %g' % a)
# row types
for ty in (9, 7, 0, 8, -1):
    pd('fx:players', pokes=ROWSET + [(PD_E(0, k), 4, ty) for k in range(14)] + [(PD_NROWS, 1, 12)], note='row type %d' % ty)
# the y window (alpha ramps): scale / pitch / top / bottom
for k1c, k20 in ((100.0, -100.0), (20.0, -20.0), (0.0, 0.0), (50.0, -10.0), (-30.0, -60.0), (5.0, 300.0)):
    for k14 in (10.0, 25.0, 1.0):
        pd('fx:players', pokes=ROWSET + [(0x803B5D1C, 4, fbits(k1c)), (0x803B5D20, 4, fbits(k20)), (0x803B5D14, 4, fbits(k14)),
                                         (PD_NROWS, 1, 12), (PD_CUR, 4, 3), (PD_SNAP, 4, 1)],
           note='window %g..%g pitch %g' % (k1c, k20, k14))
# the cursor marker (rows block, cursor 3..10) with its own highlight 0x388, confirmed or not, snap
for h in (0.0, 0.5, 1.0, 3.0, 100.0, -1.0):
    for conf in (0, 1):
        for snap in (0, 1):
            for cur, fl in ((5, 1), (6, 0)):
                pd('fx:players', pokes=ROWSET + [(PD_ROWS + 6, 1, 0), (PD_CUR, 4, cur), (PD_CONF, 1, conf), (PD_SNAP, 4, snap), (PD_NROWS, 1, 12),
                                                 (PD_B(0) + 0x388, 4, fbits(h)), (PD_E(0, cur) + 8, 4, fbits(h))],
                   note='marker highlight %g confirmed %d snap %d cursor %d shown %d' % (h, conf, snap, cur, fl))
# row 1 (second marker) hidden / alpha 0
for f1 in (0, 1):
    for y1 in (0.0, 1e4):
        pd('fx:players', pokes=ROWSET + [(PD_ROWS + 1, 1, f1), (PD_SNAP, 4, 1), (PD_NROWS, 1, 12), (0x803B5D1C, 4, fbits(-1e5 if y1 else 1e5))],
           note='row 1 shown %d window %g' % (f1, y1))

# ---- designed against the mutation survivors ------------------------------------------------------
# a non-zero x origin 0x803B5D18 (0 in the dumps: x offsets by row type, markers)
for ty in (9, 7, 0):
    for cur in (2, 5):
        pd('fx:players', pokes=ROWSET + [(0x803B5D18, 4, fbits(7.5)), (PD_NROWS, 1, 12), (PD_CUR, 4, cur)] + [(PD_E(0, k), 4, ty) for k in range(14)],
           note='x origin 7.5, row type %d, cursor %d' % (ty, cur))
# player 2 with the list: player 1's / player 0's array entries set apart (a wrong index reads them)
for sub, c in ((0, 3), (0, 6), (4, 2), (4, 5)):
    p = 1
    pk = [(PD_DRAWN + 4 * p, 4, 1), (PD_SUB + 4 * p, 4, sub), (PD_NROWS + p, 1, 10), (PD_CUR + 4 * p, 4, c), (PD_C4 + p, 1, c),
          (PD_CONF + p, 1, 0), (PD_CONF, 1, 1), (PD_SNAP + 4 * p, 4, 0), (PD_SNAP, 4, 1), (PD_D4 + p, 1, 0), (PD_CC + p, 1, 0),
          (PD_D4, 1, 1), (PD_CC, 1, 1), (PD_SPB + 4 * p, 4, fbits(0.5)), (PD_SPR + 4 * p, 4, fbits(0.25)),
          (PD_SPB, 4, fbits(900.0)), (PD_SPR, 4, fbits(900.0)), (PD_NROWS, 1, 3), (PD_CUR, 4, 0), (PD_C4, 1, 0), (0x803BA864, 4, 0)]
    pk += [(PD_E(p, k) + 4, 4, 0x100 + k) for k in range(22)] + [(PD_ROWS + 14 * p + i, 1, 1) for i in range(12)]
    pk += [(PD_ROWS + 14 * p - 14 + i, 1, 0) for i in range(14)]
    pd('fx:players', p=p, pokes=pk, note='player 2 list sub %d cursor %d, player 1 data apart' % (sub, c))
# a highlight exactly at the target (equality edges)
for h in (0.0,):
    pd('fx:players', pokes=ROWSET + [(PD_NROWS, 1, 12), (PD_CUR, 4, 3), (0x8002EB94, 4, 0)] + [(PD_E(0, k) + 8, 4, fbits(h)) for k in range(14)],
       note='frame time 0, highlights %g' % h)
