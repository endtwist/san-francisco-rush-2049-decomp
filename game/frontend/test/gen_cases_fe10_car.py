# gen_cases_fe10_car.py — cases of the car-select handler 0x803A1EAC (lane fe10,
# references/front-end-screens.md); exec'd by gen_cases_fe10.py with its globals (case, d, out).
# State: the car-select fixture (fx:car: one player, attract, mode 0) plus
# designed perturbations: players 1..4 (each with player 1's profile, rows,
# car list), game modes 0..6, attract, every input word per player, cursor /
# row kinds / option bytes at their wrap edges, confirmed flags, the slot
# list, the frame counter. Callees mipsi cannot run are stubbed on both sides
# with their arguments logged.

C_GFX = (0x8002EB70, 2, 0)            # no gfx task in flight (the leave 0x8039D05C waits on it)
C_PROF0 = 0x80146150                  # player 1's profile in the fixture
C_REC = lambda p: 0x8014A118 + 0x4C * p
C_KINDS0 = [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 11]
C_CARLIST = [2, 3, 0, 1, 7, 4, 5, 6, 8, 9, 10, 11, 12]
C_ROW, C_TOP, C_CNT = 0x803B28B8, 0x803BA038, 0x803BA050
C_KIND = lambda p, r: 0x803BA060 + 0x4C * p + 4 * r
C_CAR, C_IDX, C_LEN, C_LIST = 0x803B9FD0, 0x803B9FD4, 0x803BA020, 0x803B9FD8
C_CONF, C_ALL, C_FRAMES = 0x803BA028, 0x803BA02C, 0x803BA030
C_ARM, C_ARM0, C_SHOWN = 0x803BA048, 0x803BA04C, 0x803BA018
C_MODE, C_NPL, C_ATTR = 0x8014A110, 0x8014A108, 0x80156994
C_SETUP = ['803A0FD8']                # set-up (message queue: eret in mipsi), only reached when 0x803B28A8 == 0


def cs(*pk, n=1, mode=0, attr=1, conf=(), frames=0x118, allc=0):
    """car-select state: n players (2..: player 1's profile / rows / car list),
    game mode, attract, confirmed players, frame counter, all-confirmed flag"""
    q = [C_GFX, (C_ATTR, 1, attr), (C_MODE, 4, mode), (C_NPL, 2, n), (C_FRAMES, 4, frames), (C_ALL, 1, allc)]
    for p in range(4):
        q.append((C_CONF + p, 1, 1 if p in conf else 0))
    for p in range(1, min(n, 4)):
        q += [(C_REC(p) + 0x48, 4, C_PROF0), (C_CNT + 4 * p, 4, 11), (C_TOP + 4 * p, 4, 1), (C_ROW + 4 * p, 4, 0),
              (C_CAR + p, 1, 2), (C_SHOWN + 2 * p, 2, 2), (C_ARM + p, 1, 1), (C_LEN + 2 * p, 2, 13), (C_IDX + p, 1, 0)]
        q += [(C_KIND(p, r), 4, k) for r, k in enumerate(C_KINDS0)]
        q += [(C_LIST + 13 * p + i, 1, c) for i, c in enumerate(C_CARLIST)]
    return q + list(pk)


def C(note, *pk, stubs=(), **kw):
    """one car case; the per-frame 0x8039EF08 ends in an eret (message queue)
    with exactly two players: stubbed (both sides) there"""
    st = list(stubs) + (['8039EF08'] if kw.get('n', 1) == 2 else [])
    case('car', 'fx:car', pokes=cs(*pk, **kw), stubs=st or None, note=note)


def inp(p, edge=0, rep=0):
    return [(C_REC(p) + 4, 4, edge), (C_REC(p) + 0xC, 4, rep)]


case('car', 'fx:car', pokes=[C_GFX], note='as captured, gfx 0')
case('car', 'fx:car', pokes=cs(), note='idle')
# ---- entry ------------------------------------------------------------------
for attr in (0, 1):
    for f2570 in (0, 1):
        for venue in (0, 3):
            case('car', 'fx:car', pokes=cs((0x80152570, 1, f2570), (0x8014978C, 1, venue), attr=attr),
                 note='slot base attract %d 2570 %d venue %d' % (attr, f2570, venue))
case('car', 'fx:car', pokes=cs((0x801174BC, 4, 0x100)), note='entry state == state -> 1')
case('car', 'fx:car', pokes=cs((0x801174BC, 4, 0x80)), note='entry state != state -> 0x803A0498, 0x40000')
case('car', 'fx:car', pokes=cs((0x803B28A8, 1, 0)), stubs=C_SETUP, note='set-up called (stubbed)')
# ---- slots 1..3 against the list 0x80152028 ----------------------------------
# list: N1 (0x807F0000) -> {next N2, car 0}; N2 (0x807F0100) -> {next 0, car node 0x807F0200 (+0 -> 0x807F0210, +0x10 = 7)}
C_N1, C_N2 = 0x807F0000, 0x807F0100
C_LISTP = [(0x80152028, 4, C_N1), (C_N1, 4, 0x807F0010), (0x807F0010, 4, C_N2), (0x807F0014, 4, 0),
           (C_N2, 4, 0x807F0110), (0x807F0110, 4, 0), (0x807F0114, 4, 0x807F0200), (0x807F0200, 4, 0x807F0210), (0x807F0220, 1, 7)]
SLOT = lambda k: 0x80152698 + 4 * k
C_BASE = 0x8017AE00                   # 0x8012E6F8 in the fixture (attract, venue 0)
for v0 in (0, 1):
    for s1, s2, s3 in ((C_N2, C_N1, C_BASE + 4), (C_N1, C_N2, 0x12345678), (C_BASE, C_BASE + 8, C_BASE + 12), (0, C_N2, C_BASE - 4)):
        case('car', 'fx:car', pokes=cs(*C_LISTP, (SLOT(1), 4, s1), (SLOT(2), 4, s2), (SLOT(3), 4, s3)), stubs=['800A1A3C:%d/1' % v0],
             note='slots %X %X %X, 0x800A1A3C = %d' % (s1, s2, s3, v0))
case('car', 'fx:car', pokes=cs((SLOT(1), 4, C_BASE + 4), (SLOT(2), 4, C_BASE), (SLOT(3), 4, 7)), note='empty list, base slots')
# ---- car record gone / link -------------------------------------------------
C_CARN = [(0x807F0300, 4, 0x807F0310), (0x807F0318, 4, 0x807F0320), (0x807F0320, 4, 0x807F0330), (0x807F0340, 1, 7)]
for n in (1, 2, 3):
    for p in range(n):
        for v0 in (0, 1):
            C('car node player %d of %d, 0x800A361C = %d' % (p, n, v0), (C_REC(p) + 0x48, 4, 0x807F0300), *C_CARN, n=n,
              stubs=['800A361C:%d/1' % v0, '800CCA04/2'])
C('link flag', (0x80157244, 1, 1))
C('no players', n=0)
C('no players, frame counter 9 -> 10', n=0, frames=9)
C('no players, frame counter 8 -> 9', n=0, frames=8)
# ---- START / confirm ---------------------------------------------------------
for n in (1, 2, 3, 4):
    for p in range(n):
        for conf in ((), (p,), tuple(range(n))):
            for allc in (0, 1):
                C('START player %d of %d conf %s all %d' % (p, n, conf, allc), *inp(p, edge=4), n=n, conf=conf, allc=allc)
for n in (1, 2, 3, 4):
    for p in range(n):
        for mode in (0, 6):
            for f164 in (0, 1):
                C('A player %d of %d mode %d 164BE %d' % (p, n, mode, f164), *inp(p, edge=1), (0x801164BE, 2, f164), (0x8012E67C + p, 1, p), n=n, mode=mode)
C('B, car 5', *inp(0, edge=2), (C_CAR, 1, 5))
# ---- up / down: cursor wrap, the visible window ------------------------------
for rep in (0x400, 0x800, 0xC00):
    for row, cnt in ((0, 11), (5, 11), (10, 11), (2, 3)):
        C('rep %X row %d cnt %d' % (rep, row, cnt), *inp(0, rep=rep), (C_ROW, 4, row), (C_CNT, 4, cnt))
for row, top, cnt in ((0, 3, 11), (5, 1, 11), (5, 9, 11), (10, 2, 11), (1, 0, 3), (2, 5, 4), (4, 4, 4), (3, 3, 2)):
    C('window row %d top %d cnt %d' % (row, top, cnt), (C_ROW, 4, row), (C_TOP, 4, top), (C_CNT, 4, cnt))
for p in (1, 2):
    C('rep down player %d of 3' % p, *inp(p, rep=0x800), n=3)
# ---- left / right: not armed / d = 0 -------------------------------------------
for rep in (0x1000, 0x2000, 0x3000, 0x80, 0x3080):
    for arm, arm0 in ((0, 0), (0, 1), (1, 0), (1, 1)):
        C('held rep %X armed %d 4C %d (kind 2)' % (rep, arm, arm0), *inp(0, rep=rep), (C_ARM, 1, arm), (C_ARM0, 1, arm0), (C_ROW, 4, 2))
# ---- the car shown 0x803BA018 ------------------------------------------------------
for shown in (2, -1, 5):
    C('car shown %d' % shown, (C_SHOWN, 2, shown))
    C('car shown %d, not armed' % shown, *inp(0, rep=0x1000), (C_ARM, 1, 0), (C_SHOWN, 2, shown))
# ---- the row kinds (jump table 0x803B9740), d = -1 / +1 / 0, values at the wrap edges ----
import struct as _st
C_F = lambda x: _st.unpack('>I', _st.pack('>f', x))[0]
C_OPT = {2: (0x8011103C, (0, 1, 2)), 3: (0x80111080, (0, 4, 8)), 4: (0x8011119C, (0, 2, 4)), 5: (0x80111230, (0, 2, 5)),
         6: (0x8011128C, (0, 1, 2)), 7: (0x80111604, (0, 5, 0x1F)), 8: (0x80111648, (0, 5, 0x1F)), 9: (0x8011168C, (0, 5, 0x1F)),
         11: (0x8011157C, (0, 5, 0x14)), 12: (0x801115C0, (0, 4, 9)), 1: (0x80110E78, (0, 3, 7))}
C_LR = (0x1000, 0x2000, 0x80)


def kc(note, kind, *pk, p=0, rep=0x1000, row=0, **kw):
    """player p on row `row` of kind `kind`, held word rep (0x80 alone: d = 0, with 0x803BA04C = 1)"""
    C(note, *inp(p, rep=rep), (C_ROW + 4 * p, 4, row), (C_KIND(p, row), 4, kind), (C_ARM0 + p, 1, 1), *pk, **kw)


for kind, (base, vals) in sorted(C_OPT.items()):
    for rep in C_LR:
        for v in vals:
            for car in (2, 12):
                kc('kind %d rep %X opt = %d car %d' % (kind, rep, v, car), kind, (base + 13 + car, 1, v), (C_CAR, 1, car), (base + car, 1, 3), rep=rep)
for rep in C_LR:
    kc('kind 6 mode 4 rep %X opt 2' % rep, 6, (0x8011128C + 15, 1, 2), mode=4, rep=rep)
    kc('kind 6 mode 4 rep %X opt 0' % rep, 6, (0x8011128C + 15, 1, 0), mode=4, rep=rep)
    kc('kind 1 mode 6 rep %X' % rep, 1, mode=6, rep=rep)
    for v in (0, 5, 10):
        kc('kind 15 rep %X v %d' % (rep, v), 15, (0x803B28B0, 2, v), rep=rep)
    for f in (0.75, 1.0, 1.58, 1.62, 0.70):
        kc('kind 13 rep %X v %g' % (rep, f), 13, (0x801112DC + 0x34 + 8, 4, C_F(f)), rep=rep)
        kc('kind 14 rep %X v %g' % (rep, f), 14, (0x801113E0 + 0x34 + 8, 4, C_F(f)), rep=rep)
    for k in (19, 0x40, 0xFFFFFFFF):
        kc('kind %X rep %X' % (k, rep), k, rep=rep)
    # kind 0: the car list index wraps over the list length
    for idx, ln in ((0, 13), (12, 13), (5, 13), (2, 3)):
        # (a changed car: 0x800CCA04 loads its model through a message queue, and the per-frame
        #  0x8039EF08 does for a changed list index: both stubbed, arguments logged)
        kc('kind 0 rep %X idx %d len %d' % (rep, idx, ln), 0, (C_IDX, 1, idx), (C_LEN, 2, ln), rep=rep, stubs=['800CCA04/2', '8039EF08'])
    kc('kind 0 rep %X mode 6' % rep, 0, mode=6, rep=rep)
    # kind 10: the team, again while every other player has the same one
    for n, teams in ((2, (0, 1)), (2, (0, 3)), (3, (1, 1, 2)), (3, (0, 3, 3)), (4, (0, 1, 2, 3))):
        for p in range(n):
            kc('kind 10 rep %X n %d teams %s player %d' % (rep, n, teams, p), 10, *[(0x8012E67C + i, 1, t) for i, t in enumerate(teams)],
               p=p, n=n, rep=rep)
    # kinds 16..18: the list cursors (0x8039E200, s1 = cursor, s2 = step)
    for kind in (16, 17, 18):
        for cur in (0, C_N1, C_N2):
            # (the list without the car node: 0x8039E200 hands a node with one to 0x800CC804, which reads past the fake node)
            kc('kind %d rep %X cursor %X' % (kind, rep, cur), kind, *C_LISTP, (0x807F0114, 4, 0), (0x8015269C + 4 * (kind - 16), 4, cur), rep=rep)
# ---- confirmed players: their box --------------------------------------------
C_W8000 = '800B3FA4:8000/2'           # text width 0x8000: (s16) negative, so the unsigned "narrower" test holds
C_W10 = '800B3FA4:10/2'
C_SUMN = '800B3F50:FFFFFFF0'          # a negative height (the halving rounds toward zero)
for n in (1, 2, 3, 4):
    for conf in [tuple(c for c in range(n) if (m >> c) & 1) for m in range(1, 1 << n)]:
        C('confirmed n %d conf %s' % (n, conf), n=n, conf=conf)
for n, conf in ((1, (0,)), (2, (0,)), (2, (1,)), (3, (0,)), (3, (0, 2)), (4, (1, 2, 3))):
    for st in ([C_W8000], [C_W10], [C_W8000, C_SUMN], [C_SUMN]):
        C('confirmed n %d conf %s stubs %s' % (n, conf, st), n=n, conf=conf, stubs=st)
    C('confirmed n %d conf %s 1AD0 = 0' % (n, conf), (0x80151AD0, 2, 0), n=n, conf=conf)
# ---- mode 2: the extra boxes 0x803B9FC0[k], k = 1 .. 0x803BA00C --------------------
for cnt in (0, 1, 2, 3):
    for h1, h2 in ((0x80116E04, 0x80116E24), (0, 0x80116E24), (0x80116E04, 0)):
        for f980 in (0, 1):
            C('mode 2 boxes %d handles %X %X 803AF980 %d' % (cnt, h1, h2, f980), (0x803BA00C, 1, cnt), (0x803B9FC4, 4, h1), (0x803B9FC8, 4, h2),
              (0x803B9FCC, 4, 0x80116E44), (0x803AF980, 4, f980), mode=2)
# (a slot keeps its node through the entry check only when it is a list node or a base entry 0x803BA010 + 0/4/8;
#  the per-frame 0x8039EF08 faults on a mode-2 slot without a car (+4 = 0): stubbed there)
for st in ([], [C_W8000], [C_W10], [C_SUMN]):
    for s1 in (0, C_BASE):
        C('mode 2 box slot %X stubs %s' % (s1, st), (0x803BA00C, 1, 2), (SLOT(1), 4, s1), (SLOT(2), 4, C_BASE + 4), mode=2, stubs=st + ['8039EF08'])
# ---- every player confirmed: the race -------------------------------------------------
for n in (1, 2, 4):
    for frames in (8, 9, 0x20):
        for mode in (0, 3, 4, 6):
            C('all confirmed n %d frames %d mode %d' % (n, frames, mode), n=n, conf=tuple(range(n)), frames=frames, mode=mode)
for cnt in (0, 1, 2, 3):
    B0, B1, B2 = C_BASE, C_BASE + 4, C_BASE + 8
    for slots in ((0, B0, 0), (B0, 0, B1), (0, 0, B2), (B0, B1, B2), (0, B1, 0), (C_N1, 0, C_N2)):
        for lst in (0, 1):
            C('all confirmed mode 2 A00C %d slots %s list %d' % (cnt, slots, lst), (0x803BA00C, 1, cnt),
              *[(SLOT(1 + i), 4, v) for i, v in enumerate(slots)], (SLOT(4), 4, 9), *(C_LISTP if lst else []),
              n=1, conf=(0,), frames=9, mode=2, stubs=['800CBE8C/1', '8039EF08'])
# ---- designed stale-value cases (mutation): player 2 of 3, accepting checks, exact edges ----
C_CHK = {0: '800F7620:1/2', 1: '800F75EC:1/2', 3: '800F7604:1/2', 4: '800F75D0:1/2', 5: '800F75B0:1/2'}
C_BOX = '800B39BC/6'                  # the box: its five arguments logged (positions / widths observable)
for kind, (base, vals) in sorted(C_OPT.items()):
    for rep in C_LR:
        for v in sorted(set(vals) | {1}):
            st = [C_CHK[kind]] if kind in C_CHK else []
            kc('p1 kind %d rep %X opt = %d' % (kind, rep, v), kind, (base + 26 + 2, 1, v), (base + 13 + 2, 1, 0x11), (C_CAR + 1, 1, 2),
               (base + 2, 1, 4), p=1, n=3, rep=rep, stubs=st)
            if st:
                kc('kind %d rep %X opt = %d, check accepts' % (kind, rep, v), kind, (base + 13 + 2, 1, v), rep=rep, stubs=st)
for rep in C_LR:
    for f in (0.79000002, 1.55000007, 1.45000005, 1.0):
        fv = C_F(f)
        kc('kind 13 rep %X exact %08X' % (rep, fv), 13, (0x801112DC + 0x34 + 8, 4, fv), rep=rep)
        kc('kind 14 rep %X exact %08X' % (rep, fv), 14, (0x801113E0 + 0x34 + 8, 4, fv), rep=rep)
        kc('p1 kind 13 rep %X %08X' % (rep, fv), 13, (0x801112DC + 0x34 + 52 + 8, 4, fv), (0x801112DC + 0x34 + 8, 4, C_F(1.2)), p=1, n=3, rep=rep)
    for v in (1, 10):
        kc('p1 kind 15 rep %X v %d' % (rep, v), 15, (0x803B28B2, 2, v), (0x803B28B0, 2, 7), p=1, n=3, rep=rep)
        kc('kind 15 rep %X v %d' % (rep, v), 15, (0x803B28B0, 2, v), rep=rep)
    kc('p1 kind 12 rep %X' % rep, 12, (0x801115C0 + 26 + 2, 1, 1), (0x803BA1D4, 4, 0x1234), p=1, n=3, rep=rep)
    kc('kind 6 mode 5 rep %X opt 2' % rep, 6, (0x8011128C + 15, 1, 2), mode=5, rep=rep)
    # kind 0: list index edges with an accepting check; 0x803B9BA0 observable with 0x8039D6A4 stubbed
    for idx, ln in ((0, 13), (1, 13), (12, 13), (2, 3)):
        kc('kind 0 rep %X idx %d len %d check accepts' % (rep, idx, ln), 0, (C_IDX, 1, idx), (C_LEN, 2, ln), (C_REC(0) + 0x42, 1, 0x55),
           rep=rep, stubs=['800CCA04/2', '8039EF08', C_CHK[0]])
        kc('p1 kind 0 rep %X idx %d len %d' % (rep, idx, ln), 0, (C_IDX + 1, 1, idx), (C_LEN + 2, 2, ln), (C_IDX, 1, 3), (C_LEN, 2, 5),
           (C_REC(1) + 0x42, 1, 0x55), p=1, n=3, rep=rep, stubs=['800CCA04/2', '8039EF08', C_CHK[0], '8039D6A4'])
# input words with only the low bits set (0x401 / 0x801 / 0x3081 / 0x1001 / 0x2001 would take them)
for rep in (0x1, 0x81, 0x2081):
    C('input word %X' % rep, *inp(0, rep=rep), (C_ROW, 4, 2), (C_ARM0, 1, 1))
C('up from row 1', *inp(0, rep=0x400), (C_ROW, 4, 1))
C('down, input not armed', *inp(0, rep=0x800), (C_ARM, 1, 0))
for row, top, cnt in ((9, 8, 11), (9, 1, 11), (4, 3, 7)):
    C('window row %d top %d cnt %d' % (row, top, cnt), (C_ROW, 4, row), (C_TOP, 4, top), (C_CNT, 4, cnt))
C('car shown 0', (C_SHOWN, 2, 0), stubs=['800CCA04/2'])
# the frame counter's high bytes (cleared as one word)
for note, pk, kw in (('A', inp(0, edge=1), {}), ('START back', inp(0, edge=4), {}), ('link', [(0x80157244, 1, 1)], {})):
    C('%s, frame counter 0x12345678' % note, *pk, frames=0x12345678, **kw)
C('car gone, frame counter 0x12345678', (C_REC(0) + 0x48, 4, 0x807F0300), *C_CARN, frames=0x12345678, stubs=['800A361C:1/1'])
C('A mode 6 164BE 0x0100', *inp(0, edge=1), (0x801164BE, 2, 0x100), mode=6)
# the boxes with their arguments logged
for n, conf in ((1, (0,)), (2, (0,)), (3, (0, 2)), (4, (0, 1, 2, 3))):
    C('confirmed n %d conf %s, box logged' % (n, conf), n=n, conf=conf, stubs=[C_BOX])
for cnt in (1, 3):
    C('mode 2 boxes %d, box logged' % cnt, (0x803BA00C, 1, cnt), (0x803B9FC4, 4, 0x80116E04), (0x803B9FC8, 4, 0x80116E24),
      (0x803B9FCC, 4, 0x80116E44), mode=2, stubs=[C_BOX])
    C('mode 2 boxes %d base slots, box logged' % cnt, (0x803BA00C, 1, cnt), (SLOT(1), 4, C_BASE), (SLOT(3), 4, C_BASE + 8), mode=2,
      stubs=[C_BOX, '8039EF08'])
C('idle, box logged', stubs=[C_BOX])
# compaction: three leading empty slots need both passes and stop there
C('all confirmed mode 2 A00C 5 compaction', (0x803BA00C, 1, 5), (SLOT(4), 4, 0), (SLOT(5), 4, 9), (SLOT(6), 4, 0x77),
  n=1, conf=(0,), frames=9, mode=2, stubs=['800CBE8C/1', '8039EF08'])
for rep in C_LR:
    kc('kind 6 mode 4 rep %X opt 1' % rep, 6, (0x8011128C + 15, 1, 1), mode=4, rep=rep)
    kc('p1 kind 0 mode 6 rep %X' % rep, 0, (C_IDX + 1, 1, 1), (C_LEN + 2, 2, 13), p=1, n=3, mode=6, rep=rep,
       stubs=['800CCA04/2', '8039EF08', C_CHK[0], '8039D6A4'])
