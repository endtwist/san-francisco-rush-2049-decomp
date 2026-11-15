# gen_cases_fe10_ptcir.py — cases of gamecore/frontend/fe10_ptcir.c (lane b13a, docs/095; batch 14, docs/104);
# exec'd by gen_cases_fe10.py with its globals (case, d, out).
# Base states: real emulator entry captures (dumps/b13a/emucap.py, cov10 session circuit from power-on with pad
# input only), linked under unique names as $DUMPS/b104/ptcir/caps/<session>_f<ADDR>_<k>.bin.gz (+ .regs); second
# real states: captures of other front-end functions (RECORDS / TOTALS / options sessions, $DUMPS/b104/{ptrec,ptpg})
# whose ovl1 code words over the function equal the mainmenu fixture's, with the circuit screen words poked.
import os as _os, gzip as _gz, struct as _st
_DU = _os.environ.get('DUMPS') or _os.path.join(_os.path.dirname(_os.path.abspath(__file__)), '../../../dumps')
_CCD = _os.path.join(_DU, 'b104/ptcir/caps')
_MM = _os.path.join(_os.path.dirname(_os.path.abspath(__file__)), '../fixtures/mainmenu.bin.gz')


def _ccaps(addr, grp='ptcir'):
    dd = _os.path.join(_DU, 'b104', grp, 'caps')
    if not _os.path.isdir(dd):
        return []
    return sorted(f[:-7] for f in _os.listdir(dd) if f.endswith('.bin.gz') and ('_f%08X_' % addr) in f)


_CMEM = {}


def _cmem(path):
    if path not in _CMEM:
        try:
            _CMEM[path] = _gz.open(path).read()
        except OSError:
            _CMEM[path] = b''
    return _CMEM[path]


def _crd(path, a, n=4):
    m = _cmem(path); o = a & 0x7FFFFF
    return int.from_bytes(m[o:o + n], 'big') if o + n <= len(m) else 0


def _cregs(cap):
    r = {}
    for l in open(_os.path.join(_CCD, cap + '.regs')):
        k, v = l.split()
        r[k] = int(v, 16) & 0xFFFFFFFF
    return r


def cc(fn, cap, args=None, pokes=None, stubs=None, note='', grp='ptcir'):
    case(fn, 'fx:x', args=args, pokes=pokes, stubs=stubs, note=note or cap)
    out[-1] = out[-1].replace(d('fx:x'), '${DUMPS}/b104/%s/caps/%s.bin.gz' % (grp, cap), 1)


# callees that wait on / post to a message queue (osRecvMesg / osSendMesg: eret in mipsi), stubbed on both sides
# with their arguments logged: the menu sound 0x80092360 (4 args) and the font select 0x800B42F0 (its mutex
# around 0x800B4200; 1 arg)
SND0 = ['80092360/4', '800B42F0/1']
CIR = dict(cir_row=0x8039A448, cir_models=0x8039A4D4, cir_leave=0x8039B00C, cir_build=0x8039B560,
           cir_layout=0x8039BB80, cir_setup=0x8039BE48, cir_screen=0x8039C140)
for _fn, _a in CIR.items():
    for c in _ccaps(_a):
        cc(_fn, c, args=[_cregs(c).get('r4', 0)] if _fn == 'cir_row' else None, stubs=SND0 if _fn in ('cir_screen', 'cir_setup', 'cir_layout') else None)
# every circuit-session capture (other frames of the same screen) and the two pakcreate captures with a live
# profile (state 0x40, a Controller Pak inserted) as further real base states of every function
_ALL = sorted(set(sum((_ccaps(a) for a in CIR.values()), [])))
_PAK = [c for c in _ccaps(0x800A2378, 'ptpak') if c.endswith(('_1', '_2'))]
BASES = [(c, 'ptcir') for c in _ALL] + [(c, 'ptpak') for c in _PAK]
for _fn, _a in CIR.items():
    for c, g in BASES:
        if g == 'ptcir' and ('_f%08X_' % _a) in c:
            continue
        if _fn == 'cir_row':
            for r in range(4):
                cc(_fn, c, args=[r], grp=g, note='%s row %d' % (c, r))
        else:
            cc(_fn, c, grp=g, stubs=SND0 if _fn in ('cir_screen', 'cir_setup', 'cir_layout') else None, note='%s base' % c)

# ---- designed perturbations -------------------------------------------------------------------------------
SETUP, BUILT, SNAP, LEAVE, DLG, DLG2 = 0x803B340C, 0x803B33C0, 0x803B33C4, 0x803B3410, 0x803B3414, 0x803B3418
K0, K1, SPIN, TRO, TROT, ROW, CIRC, PROG, YN = 0x803B3424, 0x803B3428, 0x803B342C, 0x803B3448, 0x803B344C, 0x803BACF8, 0x803BAD38, 0x803BAD90, 0x803BADC4
ST, LAT, EDGE, NPL, MODE, MP, LINK, C84 = 0x801174B4, 0x801174BC, 0x8015694C, 0x8014A108, 0x8014A110, 0x801543D4, 0x80157244, 0x803B9A84
_S1 = [c for c in _ALL if c.endswith('f8039C140_1')]
_S0 = [c for c in _ALL if c.endswith('f8039C140_0')]
_SB = _S1 + [c for c in _ALL if c.endswith(('f8039C140_2', 'f8039A4D4_1'))]   # set-up circuit screens
_PROGA = 0x8013A71C                                                            # the circuit session's progress record


# (SND0 above)

SND = SND0


def scr(pk, note, bases=None, stubs=None, grp='ptcir'):
    for b in (bases if bases is not None else _S1):
        cc('cir_screen', b, pokes=pk, stubs=SND + (stubs or []), note='%s: %s' % (b, note), grp=grp)


if _S1:
    # entry latch / state
    for lat, st in ((1, 0x4000), (0x4000, 0x4000), (0x2000, 0x4000), (0, 0)):
        scr([(LAT, 4, lat), (ST, 4, st)], 'latch %X state %X' % (lat, st), _SB[:2])
    # the cursor row not offered: step forward (row 3 needs the profile word 0, rows 0 / 1 the kinds)
    for row in (0, 1, 3, 2):
        for k0, k1 in ((0, 0), (1, 0), (0, 1), (1, 1)):
            scr([(ROW, 4, row), (K0, 1, k0), (K1, 1, k1)], 'row %d kinds %d %d' % (row, k0, k1))
    # the trophy spin: edge & 7 releases the handles
    for e in (0, 1, 4, 8):
        for tro in ((0xFFFFFFFF, 0xFFFFFFFF), (3, 0xFFFFFFFF), (0xFFFFFFFF, 4), (5, 6)):
            scr([(SPIN, 1, 1), (EDGE, 4, e), (TRO, 4, tro[0]), (TROT, 4, tro[1])], 'spin edge %X trophy %X %X' % (e, tro[0], tro[1]))
    # the circuit-complete dialog
    scr([(DLG, 1, 1)], 'dialog up')
    # input: every edge bit x row x second dialog x YES/NO x kind 0
    for e in (1, 2, 4, 0x400, 0x800, 0x1000, 0x2000, 0x3000, 0x8, 0x8000):
        for row in (0, 1, 2, 3):
            for dlg2 in (0, 1):
                for yn, k0 in ((0, 0), (1, 0), (0, 1), (1, 1)):
                    if e in (0x400, 0x800, 0x8, 0x8000) and (yn or k0 and row != 0):
                        continue
                    scr([(EDGE, 4, e), (ROW, 4, row), (DLG2, 1, dlg2), (YN, 1, yn), (K0, 1, k0), (K1, 1, 1)],
                        'edge %X row %d dlg2 %d yn %d k0 %d' % (e, row, dlg2, yn, k0))
    # batch 15 drafts (docs/104): cursor up / down with kind 0 offered from every row (the wrap 0 -> 3 and the
    # stop on row 0 of step_row; the skipped combinations above), YES/NO clear
    for e in (0x400, 0x800):
        for row in (0, 1, 2, 3):
            for k0, k1 in ((1, 1), (1, 0)):
                scr([(EDGE, 4, e), (ROW, 4, row), (DLG2, 1, 0), (YN, 1, 0), (K0, 1, k0), (K1, 1, k1)],
                    'edge %X row %d, kinds %d %d offered' % (e, row, k0, k1))
    # row 2: the circuit index wraps (0x800F7564 accepts the index or not)
    for e in (0x1000, 0x2000, 0x3000):
        for c in (0, 3, 1, -1, 4):
            scr([(EDGE, 4, e), (ROW, 4, 2), (CIRC, 4, c)], 'circuit edge %X index %d' % (e, c))
            scr([(EDGE, 4, e), (ROW, 4, 2), (CIRC, 4, c)], 'circuit edge %X index %d, F7564 = 1' % (e, c), stubs=['800F7564:1/1'])
    # row 1: the race counter s16 0x803B9A84 against the record's s8 +9
    for e in (0x1000, 0x2000, 0x3000):
        for v in (0, 1, -1, 2, 5):
            for r9 in (0, 2, -1):
                scr([(EDGE, 4, e), (ROW, 4, 1), (K1, 1, 1), (C84, 2, v), (_PROGA + 9, 1, r9)], 'race counter edge %X v %d rec+9 %d' % (e, v, r9))
    # players' car nodes (0x800A361C: the car record gone), link flag, leave requests
    NODE = [(0x807F0000, 4, 0x807F0010), (0x807F0010 + 0x10, 1, 2)]
    for n in (0, 1, 2, 3):
        for p in range(max(n, 1)):
            for v0 in (0, 1):
                pk = [(NPL, 2, n)] + [(0x8014A118 + 0x4C * k + 0x48, 4, 0x80146150) for k in range(1, 4)]
                pk += [(0x807F1000 + 0x40 * k, 4, 0x807F1100 + 0x40 * k) for k in range(4)]
                pk += [(0x807F1100 + 0x40 * k + 0x2C, 4, 0x801392F0) for k in range(4)]   # the progress chain as the real one
                pk += [(0x8014A118 + 0x4C * p + 0x48, 4, 0x807F1000 + 0x40 * p), (0x807F1100 + 0x40 * p + 8, 4, 0x807F0000)] + NODE
                if p != 0:
                    pk += [(0x8014A118 + 0x48, 4, 0x80146150)]
                scr(pk, 'players %d, player %d car node, A361C %d' % (n, p, v0), stubs=['800A361C:%d/1' % v0])
    # models not built: fe_cir_models returns at once, so the snap word the input paths set stays visible; the
    # row-3 dialog's s8 0x803B341C / 0x803B3420 preset non-zero
    for e in (1, 2, 4, 0x3000):
        for row in (2, 3):
            for dlg2 in (0, 1):
                scr([(BUILT, 4, 0), (SNAP, 4, 0), (EDGE, 4, e), (ROW, 4, row), (DLG2, 1, dlg2), (K0, 1, 1), (K1, 1, 1),
                     (0x803B341C, 1, 1), (0x803B3420, 1, 1)], 'not built, edge %X row %d dlg2 %d' % (e, row, dlg2))
    for e in (0, 1):
        scr([(BUILT, 4, 0), (SNAP, 4, 0), (SPIN, 1, 1), (EDGE, 4, e)], 'not built, spin, edge %X' % e)
    # row 3 not offered (the master profile's +8 word set: a car node): the forward step wraps to row 0
    for k0 in (0, 1):
        for row in (3, 2):
            scr([(ROW, 4, row), (K0, 1, k0), (0x801391F8 + 8, 4, 0x807F0000)] + NODE, 'row %d, profile +8 set, k0 %d' % (row, k0),
                stubs=['800A361C:0/1'])
    # a cursor value outside 0..3 (offered by fe_cir_row_ok) on select
    for row in (5, -1, 4):
        for e in (1, 2):
            scr([(ROW, 4, row), (EDGE, 4, e), (K0, 1, 1)], 'row %d edge %d' % (row, e))
    for link in (0, 1, -1):
        for lv in (0, 1, 2, 3):
            for row in (0, 1, 2, 3):
                scr([(LINK, 1, link), (LEAVE, 4, lv), (ROW, 4, row), (K0, 1, 1), (K1, 1, 1)], 'link %d leave %d row %d' % (link, lv, row))
# not set up: the set-up runs first (on the screen's first frame captures and the pakcreate states)
for b, g in [(c, 'ptcir') for c in _S0] + [(c, 'ptpak') for c in _PAK]:
    for k0, k1 in ((0, 0), (1, 1)):
        cc('cir_screen', b, pokes=[(LAT, 4, 1), (SETUP, 1, 0), (K0, 1, k0), (K1, 1, k1)], stubs=SND0, note='%s: set-up, kinds %d %d' % (b, k0, k1), grp=g)

# unbuilt circuit screens (the set-up / build / layout captures) and the pakcreate states (their progress record poked)
_SU = [(c, 'ptcir') for c in _ALL if c.endswith(('f8039B560_0', 'f8039BB80_0', 'f8039BE48_0', 'f8039C140_0'))]
_SUP = [(c, 'ptpak') for c in _PAK]
_PROGP = 0x8028AC74


def fn_on(fn, bases, pk, note, stubs=None):
    for b, g in bases:
        p = list(pk)
        if g == 'ptpak':
            p = [(a if a not in (_PROGA + 4, _PROGA + 8, _PROGA + 9) else a - _PROGA + _PROGP, n, v) for a, n, v in p]
            if not any(a == PROG for a, n, v in p):
                p.append((PROG, 4, _PROGP))
        elif not any(a == PROG for a, n, v in p):
            p.append((PROG, 4, _PROGA))
        cc(fn, b, pokes=p, stubs=SND + (stubs or []), grp=g, note='%s: %s' % (b, note))


# ---- 0x8039BE48 fe_cir_setup: players, progress record (+4 started, +9 race), the trophy (s8 0x80154451 kind)
for n in (0, 1, 2, 4):
    fn_on('cir_setup', _SU[:1] + _SUP[:1], [(NPL, 2, n)] + [(0x8014A118 + 0x4C * k + 0x48, 4, 0x80146150) for k in range(1, 4)], 'players %d' % n)
for st, r9 in ((0, 0), (1, 0), (0, 1), (1, 1), (1, 3), (1, -1), (1, 8)):
    for k640 in (0, 3, 8):
        for kind in (0, 1, 2, 3, -1):
            if kind and (st == 0 or k640 != 0):
                continue
            fn_on('cir_setup', _SU[:1] + (_SUP[:1] if kind in (0, 2) else []),
                  [(_PROGA + 4, 1, st), (_PROGA + 9, 1, r9), (0x80154640, 1, k640), (0x80154451, 1, kind)],
                  'progress +4 %d +9 %d, 0x80154640 %d, trophy kind %d' % (st, r9, k640, kind))

# ---- 0x8039B00C fe_cir_leave: models built or not, the state mask, the blit / box / trophy handles
_BL = [(c, 'ptcir') for c in _ALL if c.endswith(('f8039C140_1', 'f8039A4D4_0'))]
for st in (0x4000, 0x1, 0x80000000, 0x40000, 0x7C03FFFE):
    fn_on('cir_leave', _BL[:1], [(ST, 4, st)], 'state %X' % st)
for b408, box in ((0, 0), (0x80146290, 0), (0, 0x80116DE4)):
    for tro, trot in ((0xFFFFFFFF, 0xFFFFFFFF), (7, 0xFFFFFFFF), (0xFFFFFFFF, 8), (0x2, 0x3)):
        fn_on('cir_leave', _BL + _SU[:1], [(0x803B3408, 4, b408), (0x803BACF0, 4, box), (TRO, 4, tro), (TROT, 4, trot)],
              'blit %X box %X trophy %X %X' % (b408, box, tro, trot))
for k in range(12):
    fn_on('cir_leave', _BL[:1], [(0x803B30C0 + 0x40 * k + 4, 4, 0xFFFFFFFF)] + [(0x803B30C0 + 0x40 * j + 4, 4, j) for j in range(k)],
          'models 0..%d set, %d none' % (k - 1, k))

# ---- 0x8039B560 fe_cir_build: some records already built
for k in (0, 3, 11):
    fn_on('cir_build', _SU[:2] + _SUP[:1], [(0x803B30C0 + 0x40 * k + 4, 4, 5)], 'record %d already built' % k)
for lang in (0, 1, 0x11):
    fn_on('cir_build', _SU[:1], [(0x80140BDC, 1, lang)], 'language %d' % lang)

# ---- 0x8039BB80 fe_cir_layout: circuit kinds offered, players (names of both), widths
for k0, k1 in ((0, 0), (1, 0), (0, 1), (1, 1)):
    for n in (1, 2, 3, 0):
        for mp in (0, 1):
            fn_on('cir_layout', _SU[:1] + (_SUP[:1] if n == 1 else []),
                  [(K0, 1, k0), (K1, 1, k1), (NPL, 2, n), (MP, 1, mp)] + [(0x8014A118 + 0x4C * k + 0x48, 4, 0x80146150) for k in range(1, 4)],
                  'kinds %d %d players %d master %d' % (k0, k1, n, mp))
for w, top in ((0, 0), (0x7FF0, 0), (-0x100, 0), (0, 0x100), (0, -0x200), (0x40, 0x7F)):
    for k1 in (0, 1):
        fn_on('cir_layout', _SU[:1], [(K1, 1, k1), (K0, 1, 1), (0x803B9A86, 2, w), (0x803B9A8C, 2, top), (NPL, 2, 1)],
              'width preset %d top %d k1 %d' % (w, top, k1))
# the text width 0x800B3FA4 stubbed to designed values (both sides): every max / clamp comparison both ways
for wv in (0x10, 0xFFFFFFF0, 0, 0x200):
    for k0 in (0, 1):
        for n in (1, 2):
            fn_on('cir_layout', _SU[:1], [(K1, 1, 1), (K0, 1, k0), (NPL, 2, n), (0x8014A118 + 0x4C + 0x48, 4, 0x80146150)],
                  'width %X k0 %d players %d' % (wv, k0, n), stubs=['800B3FA4:%X/2' % wv])

# the circuit-kind line wider than every player line (1 player: the max is kept): the string table entries
# +0x10C / +0x130 of *0x8017A4E4 pointed at a long string written at 0x807F2000
if _SU:
    _tb = _crd(_os.path.join(_CCD, _SU[0][0] + '.bin.gz'), 0x8017A4E4)
    _LONG = [(0x807F2000 + 4 * i, 4, 0x57575757) for i in range(12)] + [(0x807F2030, 4, 0)]
    for k0 in (0, 1):
        for n in (1, 2):
            fn_on('cir_layout', _SU[:1], [(K1, 1, 1), (K0, 1, k0), (NPL, 2, n), (0x8014A118 + 0x4C + 0x48, 4, 0x80146150),
                                          (_tb + 0x10C, 4, 0x807F2000), (_tb + 0x130, 4, 0x807F2000)] + _LONG,
                  'long circuit-kind text, k0 %d players %d' % (k0, n))

# ---- 0x8039A448 fe_cir_row_ok: every row with the kinds offered / not and the master profile's +8 word set
for k0, k1 in ((1, 0), (0, 1), (1, 1)):
    for r in range(5):
        for w8 in (0, 0x807F0000):
            for b, g in _SU[:1] + _SUP[:1]:
                q = 0x801391F8 if g == 'ptcir' else 0x8013E5D8
                cc('cir_row', b, args=[r], pokes=[(K0, 1, k0), (K1, 1, k1), (q + 8, 4, w8)], grp=g,
                   note='%s: row %d kinds %d %d +8 %X' % (b, r, k0, k1, w8))

# row 3 with the master player 1 (a second profile at 0x807F3000 whose word +8 differs from player 0's), the
# neighbouring master byte 0x801543D5 set, and single-byte values of the +8 word
for mp, nb in ((1, 0), (0, 1), (1, 1)):
    for w8 in (0, 0x807F0000):
        for b, g in _SU[:1]:
            cc('cir_row', b, args=[3], pokes=[(MP, 1, mp), (MP + 1, 1, nb), (0x8014A118 + 0x4C + 0x48, 4, 0x807F3000), (0x807F3000, 4, 0x807F3100),
                                              (0x807F3108, 4, w8), (0x801391F8 + 8, 4, 0x807F0000 - w8)], grp=g,
               note='%s: row 3, master %d, byte D5 %d, player 1 +8 %X' % (b, mp, nb, w8))
for w8 in (0x01000000, 0x00000001, 0x00010000):
    for b, g in _SU[:1]:
        cc('cir_row', b, args=[3], pokes=[(0x801391F8 + 8, 4, w8), (0x801391F8 + 12, 4, 0)], grp=g, note='%s: row 3, +8 word %X' % (b, w8))

# the trophy kind with no player sync before it (0x800CDA90 may rewrite the kind byte)
for kind in (3, 4, -1, 0x7F):
    fn_on('cir_setup', _SU[:1], [(NPL, 2, 0), (0x8014A118 + 0x4C + 0x48, 4, 0x80146150), (_PROGA + 4, 1, 1), (_PROGA + 9, 1, 1), (0x80154640, 1, 0), (0x80154451, 1, kind)],
          'no players, trophy kind %d' % kind)
# 0x800F34D8 recomputes the trophy kind byte 0x80154451 and the race limit 0x80154640 from the profile: stubbed
# (both sides) so the poked kind reaches the kind test
for kind in (0, 2, 3, 4, -1):
    for r9, k640 in ((1, 0), (0, 2)):
        fn_on('cir_setup', _SU[:1], [(_PROGA + 4, 1, 1), (_PROGA + 9, 1, r9), (0x80154640, 1, k640), (0x80154451, 1, kind)],
              'trophy kind %d +9 %d limit %d, 0x800F34D8 stubbed' % (kind, r9, k640), stubs=['800F34D8'])

# ---- 0x8039A4D4 fe_cir_models: the per-frame animation of the built screen ------------------------------------
# bases: the screen's own captures (snap set / clear) and the other built frames of the session
_MB = [(c, 'ptcir') for c in _ALL if c.endswith(('f8039A4D4_0', 'f8039A4D4_1', 'f8039C140_1', 'f8039A448_3'))]


def _fw(x):
    return _st.unpack('>I', _st.pack('>f', x))[0]


MOD = 0x803B30C0
def mo(pk, note, bases=None):
    for b, g in (bases or _MB[:2]):
        cc('cir_models', b, pokes=pk, grp=g, note='%s: %s' % (b, note))


mo([(SPIN, 1, 1)], 'trophy spin', _MB)
mo([(SPIN, 1, 2)], 'spin byte 2 (not 1)')
mo([(BUILT, 4, 0)], 'not built')
for dl, d2 in ((1, 0), (0, 1), (1, 1)):
    mo([(DLG, 1, dl), (DLG2, 1, d2)], 'dialogs %d %d' % (dl, d2))
for row in (0, 1, 2, 3, 5):
    for k0, k1 in ((0, 0), (1, 0), (0, 1), (1, 1)):
        mo([(ROW, 4, row), (K0, 1, k0), (K1, 1, k1)], 'row %d kinds %d %d' % (row, k0, k1))
# the highlight word +8 of every row, selected (towards pi) and not (towards 0), with and without the snap
for snap in (0, 1):
    for row in (0, 2):
        for hl in (-1.0, 0.0, 1.0, 3.14159, 3.2, 5.0, 1e-6):
            mo([(SNAP, 4, snap), (ROW, 4, row), (K0, 1, 1), (K1, 1, 1)] + [(MOD + 0x40 * k + 8, 4, _fw(hl)) for k in range(4)],
               'snap %d row %d highlight %g' % (snap, row, hl))
# the row positions +0x34 (the follow step towards the target y, the speed word 0x803BA22C, the alpha window)
for y in (300.0, 170.0, 158.0, 150.0, 125.0, 121.0, 119.0, 100.0, 60.0, 10.0, -5.0, -30.0, -45.0, -100.0):
    for spd in (0.0, 200.0, 1000.0):
        mo([(SNAP, 4, 0), (ROW, 4, 1), (K0, 1, 1), (K1, 1, 1), (0x803BA22C, 4, _fw(spd))] + [(MOD + 0x40 * k + 0x34, 4, _fw(y)) for k in range(4)],
           'rows at y %g speed %g' % (y, spd), _MB[1:2])
for y0 in (-200.0, -60.0, 20.0):
    for top, bot in ((120.0, 0.0), (300.0, 250.0), (-50.0, -100.0), (100.0, 60.0)):
        mo([(SNAP, 4, 1), (K0, 1, 1), (K1, 1, 1), (0x803B33D4, 4, _fw(top)), (0x803B33D8, 4, _fw(bot))]
           + [(MOD + 0x40 * k + 0x34, 4, _fw(y0)) for k in range(4)], 'window %g %g y0 %g (snap)' % (top, bot, y0), _MB[:1])
for sc, pitch in ((0.5, 40.0), (2.0, 40.0), (1.0, 100.0), (1.0, 10.0)):
    mo([(0x803B33C8, 4, _fw(sc)), (0x803B33CC, 4, _fw(pitch)), (K0, 1, 1), (K1, 1, 1)], 'scale %g pitch %g' % (sc, pitch))
# the trophy: its angle +0x1C8 wraps at 2 pi, its y +0x1F4 follows (speed word 0x803BA228)
for ang in (0.0, 6.2, 6.3, 7.0, -1.0, 100.0):
    mo([(MOD + 0x1C8, 4, _fw(ang))], 'trophy angle %g' % ang)
for ty in (500.0, 100.0, 90.0, 80.0, 0.0, -300.0):
    for spd in (0.0, 180.0, 2000.0):
        for row in (0, 2):
            mo([(SNAP, 4, 0), (ROW, 4, row), (K0, 1, 1), (K1, 1, 1), (MOD + 0x1F4, 4, _fw(ty)), (0x803BA228, 4, _fw(spd))],
               'trophy y %g speed %g row %d' % (ty, spd, row), _MB[1:2])
# the model show / hide calls logged (0x8008B0D8 / 0x8008AE8C stubbed on both sides): which handles, in which order
for dl, d2 in ((0, 0), (1, 0), (0, 1)):
    for row in (1, 2):
        cc('cir_models', _MB[1][0], pokes=[(DLG, 1, dl), (DLG2, 1, d2), (ROW, 4, row), (K0, 1, 1), (K1, 1, 1)], grp='ptcir',
           stubs=['8008B0D8/3', '8008AE8C/3'], note='model calls logged, dialogs %d %d row %d' % (dl, d2, row))
cc('cir_models', _MB[1][0], pokes=[(SPIN, 1, 1)], grp='ptcir', stubs=['8008B0D8/3', '8008AE8C/3'], note='model calls logged, spin')
# the colour word 0x803B345C copied for the text colour calls (neighbouring words distinct)
mo([(0x803B3458, 4, 0x01020304), (0x803B345C, 4, 0x11223344), (0x803B3460, 4, 0x55667788)], 'colour words')
# equality edges of the follow step: dt 0.25, row 0 is 135 below / above its target 120 (rows 1..3 at theirs:
# 80 / 40 / 0, all offered), the speed word 0 (computed 810 -> clamped to 540, a step of exactly 135) or 810
# (kept); row 0 90 off (computed 540 = the clamp)
for y0 in (-15.0, 255.0, 30.0, 210.0):
    for spd in (0.0, 810.0, 540.0):
        mo([(SNAP, 4, 0), (ROW, 4, 1), (K0, 1, 1), (K1, 1, 1), (0x8002EB94, 4, _fw(0.25)), (0x803BA22C, 4, _fw(spd)),
            (MOD + 0x34, 4, _fw(y0)), (MOD + 0x74, 4, _fw(80.0)), (MOD + 0xB4, 4, _fw(40.0)), (MOD + 0xF4, 4, _fw(0.0))],
           'follow edge: row 0 at %g, speed %g, dt 0.25' % (y0, spd), _MB[1:2])
# the highlight exactly at the text-switch value f32 0x803B957C (no time passes: dt 0)
if _MB:
    _hp = _crd(_os.path.join(_CCD, _MB[1][0] + '.bin.gz'), 0x803B957C)
    mo([(SNAP, 4, 0), (ROW, 4, 1), (0x8002EB94, 4, 0)] + [(MOD + 0x40 * k + 8, 4, _hp) for k in range(4)], 'highlight = the switch value, dt 0',
       _MB[1:2])

# ---- 0x8039B120 unl_circuit_progress (no entry capture exists: every circuit-session / pakcreate state with
# its progress record poked): record +4 started, +8 circuits won, +9 race against the limit s8 0x80154640,
# attract s8 0x80156994; the unlock bytes 0x80150E89.. / 0x80150DDC.. / 0x80150F7D.. cleared first
_UNLB = [(a, 1, 0) for a in (0x80150E89, 0x80150E8A, 0x80150E8B, 0x80150DDC, 0x80150DDD, 0x80150F7D, 0x80150F7E, 0x80150F7F)]
_UB = [(c, 'ptcir') for c in _ALL] + [(c, 'ptpak') for c in _PAK]
for b, g in _UB:
    fn_on('cir_unl', [(b, g)], _UNLB + [(K0, 1, 0x5A), (K1, 1, 0x5A)], 'base, unlocks cleared')
for st in (0, 1, 2):
    for won in (0, 1, 2, 3, 4, -1):
        for r9, lim in ((0, 3), (3, 3), (4, 3), (-1, 0), (2, -1)):
            for att in (0, 1):
                if st == 2 and (r9, lim) != (0, 3):
                    continue
                fn_on('cir_unl', _UB[:1] + (_SUP[:1] if won == 2 else []),
                      _UNLB + [(K0, 1, 0x5A), (K1, 1, 0x5A), (_PROGA + 4, 1, st), (_PROGA + 8, 1, won), (_PROGA + 9, 1, r9),
                               (0x80154640, 1, lim), (0x80156994, 1, att)],
                      'started %d won %d race %d limit %d attract %d' % (st, won, r9, lim, att))

# ---- the text helpers 0x8039B908 / 0x8039B988 / 0x8039BA28 / 0x8039BAE0 (no entry captures: the circuit /
# pakcreate states; buffer at 0x807F4000 pre-filled; the player's u16 0x80154452 / byte 0x80154451, the race
# +9 and the limit)
BUF = 0x807F4000
_FILL = [(BUF + 4 * i, 4, 0xA5A5A5A5) for i in range(32)]
for fn, nargs in (('cir_s908', 2), ('cir_s988', 2), ('cir_sa28', 1), ('cir_sae0', 1)):
    for b, g in _UB:
        p = [(BUF + 4 * i, 4, 0xA5A5A5A5) for i in range(32)]
        if g == 'ptpak':
            p.append((PROG, 4, _PROGP))
        else:
            p.append((PROG, 4, _PROGA))
        cc(fn, b, args=[BUF, 0][:nargs], pokes=p, grp=g, note='%s: base, player 0' % b)
    for pl in (0, 1, 3):
        for v in (0, 1, 2, 7, 0xFF, 0x1234):
            pk = _FILL + [(0x80154452 + 0x4C * pl, 2, v)] if fn == 'cir_s908' else _FILL + [(0x80154451 + 0x4C * pl, 1, v & 3)]
            if fn in ('cir_s908', 'cir_s988'):
                for b, g in _UB[:1] + _SUP[:1]:
                    pp_ = list(pk) + [(PROG, 4, _PROGA if g == 'ptcir' else _PROGP)]
                    cc(fn, b, args=[BUF, pl], pokes=pp_, grp=g, note='%s: player %d value %X' % (b, pl, v))
    if fn in ('cir_sa28', 'cir_sae0'):
        for r9 in (0, 1, 2, 3, -1, 9):
            for lim in (0, 1, 2, 3, 4, 10):
                for b, g in _UB[:1] + (_SUP[:1] if lim == 3 else []):
                    rec = _PROGA if g == 'ptcir' else _PROGP
                    cc(fn, b, args=[BUF], pokes=_FILL + [(PROG, 4, rec), (rec + 9, 1, r9), (0x80154640, 1, lim)], grp=g,
                       note='%s: race %d limit %d' % (b, r9, lim))
