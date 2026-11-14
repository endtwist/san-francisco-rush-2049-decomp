# gen_cases_fe10_ptpg.py — cases of gamecore/frontend/fe10_ptpg.c (lane b13a, docs/095; batch 14, docs/104);
# exec'd by gen_cases_fe10.py with its globals (case, d, out).
# Base states: real emulator entry captures (dumps/b13a/emucap.py, cov10 sessions totals / options from power-on
# with pad input only), linked under unique names as $DUMPS/b104/ptpg/caps/<session>_f<ADDR>_<k>.bin.gz (+ .regs).
# Designed perturbations on top (pokes of the screen words the drawers read).
import os as _os, gzip as _gz, struct as _st
_DU = _os.environ.get('DUMPS') or _os.path.join(_os.path.dirname(_os.path.abspath(__file__)), '../../../dumps')
_PGD = _os.path.join(_DU, 'b104/ptpg/caps')


def _gcaps(addr):
    if not _os.path.isdir(_PGD):
        return []
    return sorted(f[:-7] for f in _os.listdir(_PGD) if f.endswith('.bin.gz') and ('_f%08X_' % addr) in f)


def _gregs(cap):
    r = {}
    for l in open(_os.path.join(_PGD, cap + '.regs')):
        k, v = l.split()
        r[k] = int(v, 16) & 0xFFFFFFFF
    return r


def gc(fn, cap, args=None, pokes=None, stubs=None, note=''):
    case(fn, 'fx:x', args=args, pokes=pokes, stubs=stubs, note=note or cap)
    out[-1] = out[-1].replace(d('fx:x'), '${DUMPS}/b104/ptpg/caps/%s.bin.gz' % cap, 1)


def _fw(f):
    return _st.unpack('>I', _st.pack('>f', f))[0]


PG = dict(pg_page=0x803AD57C, pg_list=0x803AA3D8, pg_time=0x803AC330, pg_laps=0x803ACF5C, pg_counts=0x803ACD5C,
          pg_stats=0x803ACA94, pg_totals=0x803AD0D4)


def _args(fn, c):
    r = _gregs(c)
    if fn == 'pg_page':
        return [r.get('r4', 0)]
    if fn == 'pg_time':
        return ['f:%X' % r.get('f12', 0), r.get('r4', 0)]
    if fn == 'pg_laps':
        return [r.get('r20', 0)]
    return None


for _fn, _a in PG.items():
    for c in _gcaps(_a):
        gc(_fn, c, args=_args(_fn, c))

# ---- designed states -------------------------------------------------------------------------------
MODE, PAK, TRK, KIND, SUB, STATI = 0x803BA804, 0x803BA800, 0x803BA858, 0x803BA880, 0x803BA860, 0x803BA818
KMH = 0x80146111
DLG_A, DLG_B, DLG_C, CUR, CTL, NCNT = 0x803BA84D, 0x803BA850, 0x803BA854, 0x803BA808, 0x803B65A4, 0x803BA830
ROWS = 0x803B5F28
NOTES = 0x8012E6E0


def notes(ctls, strs=None, recbase=0x80150EFC):
    """a fake Controller Pak note list at 0x807F0000: link L_i -> node N_i (+0 next link, +4 prev link,
    +8 -> P_i -> D_i, D_i +0x10 = controller, +0x14 the note text, +0x2C -> R, *R = the record base);
    returns (pokes, [links])"""
    q, links = [], []
    n = len(ctls)
    for i, c in enumerate(ctls):
        L = 0x807F0000 + 0x100 * i
        N, P, Dd = L + 0x40, L + 0x80, L + 0xA0
        links.append(L)
        q += [(L, 4, N), (N, 4, 0x807F0000 + 0x100 * (i + 1) if i + 1 < n else 0),
              (N + 4, 4, 0x807F0000 + 0x100 * (i - 1) if i > 0 else 0), (N + 8, 4, P), (P, 4, Dd), (Dd + 0x10, 1, c),
              (N + 0x2C, 4, 0x807F0F00)]
        s = (strs[i] if strs else 'NOTE%d' % i).encode() + b'\0'
        for k in range(0, len(s), 4):
            w = s[k:k + 4].ljust(4, b'\0')
            q.append((N + 0x14 + k, 4, int.from_bytes(w, 'big')))
    q.append((0x807F0F00, 4, recbase))
    return q, links


def fakepak(base=0x80150EFC):
    q, links = notes([0], recbase=base)
    return q + [(PAK, 4, links[0])]


TC = _gcaps(0x803AC330)
if TC:
    for c in TC[:2]:
        buf = _gregs(c).get('r4', 0)
        for t in (0.0, 1.5, 59.999, 60.0, 61.25, 3599.999, 6000.5, 0.0004, -0.0, -1.0, -61.5, 1e6, 4e7):
            gc('pg_time', c, args=['f:%X' % _fw(t), buf], note='seconds %s' % t)
        # out-of-range conversions (cvt.w.s invalid: the ROM faults, INVALID lines; float->int overflow rows HWONLY)
        for t in (3e9, float('inf'), float('nan')):
            gc('pg_time', c, args=['f:%X' % _fw(t), buf], note='seconds %s (overflow)' % t)

LC = _gcaps(0x803ACF5C)
if LC:
    for c in (LC[0], LC[-1]):
        for s4 in (0, 1, 2):
            for tv in (0, 1, 2, 5, 11, 12, 13, -1, -2, -5):
                gc('pg_laps', c, args=[s4], pokes=[(TRK, 1, tv)], note='page %d track %d' % (s4, tv))
            gc('pg_laps', c, args=[s4], pokes=fakepak() + [(TRK, 1, 3)], note='page %d pak' % s4)
            gc('pg_laps', c, args=[s4], pokes=fakepak() + [(TRK, 1, -3)], note='page %d pak track -3' % s4)
        # times in every cell
        for k, t in enumerate((0.0, 75.5, 1.0, 3599.5, 12.25)):
            gc('pg_laps', c, args=[1], pokes=[(TRK, 1, 0)] + [(0x80150F88 + 4 + 20 + 4 * j, 4, _fw(t if j == k else 30.0 + j)) for j in range(5)],
               note='lap cell %d time %s' % (k, t))

for fn, addr in (('pg_counts', 0x803ACD5C), ('pg_stats', 0x803ACA94), ('pg_totals', 0x803AD0D4)):
    cs = _gcaps(addr)
    if not cs:
        continue
    for c in (cs[1], cs[-1]):   # totals_f803AD0D4_0 as captured: ROM fault (eret 0x8000D294, INVALID)
        for tv in (0, 1, 3, 12, 13, -1, -4):
            gc(fn, c, pokes=[(TRK, 1, tv)], note='track %d' % tv)
            gc(fn, c, pokes=fakepak() + [(TRK, 1, tv)], note='pak, track %d' % tv)
        for kmh in (0, 1):
            gc(fn, c, pokes=[(KMH, 1, kmh)], note='km/h %d' % kmh)
            gc(fn, c, pokes=fakepak() + [(KMH, 1, kmh), (TRK, 1, 2)], note='pak km/h %d' % kmh)

TT = _gcaps(0x803AD0D4)
if TT:
    for c in (TT[1], TT[-1]):
        # the track record +0x40 total time, u16 +0x44 race count (average = time / count), +0x58 speed word
        for tm, n in ((0.0, 0), (0.0, 3), (125.5, 0), (125.5, 1), (125.5, 7), (3599.0, 0xFFFF), (7.75, 0x8000)):
            for kmh in (0, 1):
                gc('pg_totals', c, pokes=[(TRK, 1, 0), (KMH, 1, kmh), (0x80150F88 + 0x40, 4, _fw(tm)), (0x80150F88 + 0x44, 2, n),
                                          (0x80150F88 + 0x58, 4, 1234 + n)], note='time %s count %d km/h %d' % (tm, n, kmh))
        for w in (0, 5, 0xFFFFFFFF, 0x80000000, 99999):
            gc('pg_totals', c, pokes=fakepak() + [(TRK, 1, 0), (KMH, 1, 1), (0x80150F88 + 0x58, 4, w), (0x80150F88 + 0x5C, 2, 0x1234)],
               note='pak speed word %X' % w)

SC = _gcaps(0x803ACA94)
if SC:
    for c in (SC[0], SC[-1]):
        for b in (0, 0x00FF, 0xFF00, 0x1234):
            gc('pg_stats', c, pokes=fakepak() + [(TRK, 1, 14), (0x80151410 + 14 * 64 - 0x500 + 0x3C, 2, b)], note='pak stat bits %X' % b)
        # the pak block (record base 0x80150EFC: block = base + 64 v + 0xC): every field distinct, the bit word
        # +0x3C with low / high byte patterns
        for b in (0x00A5, 0x5A00, 0xFFFF, 0x0180, 0x7F01):
            blk = 0x80150EFC + 14 * 64 + 0xC
            gc('pg_stats', c, pokes=fakepak() + [(TRK, 1, 14)] + [(blk + 4 * k, 4, 0x01020304 * (k + 1) + k) for k in range(15)]
               + [(blk + 0x3C, 2, b), (blk + 0x3E, 2, 0x9999)], note='pak block filled, bits %X' % b)

# every field of the selected track record distinct (RAM and pak path, forward / mirror track): the reads at
# their exact offsets (times f32 +4..+0x40, u16 counters +0x44..+0x56, speed +0x58, bits +0x5C)
def _recfill(addr, seed):
    q = [(addr + 4 * k, 4, _fw(10.5 + 7.25 * k + seed)) for k in range(17)]
    q += [(addr + 0x44 + 2 * k, 2, 0x111 * (k + 1) + seed) for k in range(10)]
    q += [(addr + 0x58, 4, 4321 + seed), (addr + 0x5C, 2, 0xA5C3 ^ seed), (addr + 0x5E, 2, 0x7777)]
    return q
for fn, cs in (('pg_totals', _gcaps(0x803AD0D4)[1:]), ('pg_laps', _gcaps(0x803ACF5C)), ('pg_counts', _gcaps(0x803ACD5C))):
    if not cs:
        continue
    for c in (cs[0], cs[-1]):
        for tv in (0, 1, 2, 3, 13):
            t = tv // 2 + (6 if tv & 1 else 0)
            q = _recfill(0x80150F88 + 0x60 * t, tv) + _recfill(0x80150F88 + 0x60 * (t + 1), 0x40 + tv)
            q += [(0x80151578 - 0x90 + 12 * tv + 2 * k, 2, 0x1357 + 0x101 * k) for k in range(6)]
            args = [1] if fn == 'pg_laps' else None
            gc(fn, c, args=args, pokes=q + [(TRK, 1, tv)], note='record filled, track %d' % tv)
            gc(fn, c, args=args, pokes=q + fakepak() + [(TRK, 1, tv), (KMH, 1, 1)], note='pak record filled, track %d' % tv)

# ---- 0x803AD57C the page callback --------------------------------------------------------------------
PC = _gcaps(0x803AD57C)
if PC:
    a0 = _gregs(PC[0]).get('r4', 0)
    # TOTALS-page captures (mode 1): f803AD57C_4 as captured faults in the ROM (a callee reaches eret at 0x8000D294,
    # INVALID), and the options captures are the RECORDS page (mode 0) without a TOTALS set-up; _5 / _11 run
    bases = [c for c in PC if c in ('totals_f803AD57C_5', 'totals_f803AD57C_11')]
    for c in PC:
        if c.startswith('options_'):
            for m in (0, 2):
                gc('pg_page', c, args=[_gregs(c).get('r4', 0)], pokes=[(MODE, 4, m)], note='RECORDS state, mode %d' % m)
    for c in bases:
        a0 = _gregs(c).get('r4', 0)
        for m in (0, 1, 2, -1):
            gc('pg_page', c, args=[a0], pokes=[(MODE, 4, m)], note='mode %d' % m)
        # every page index (pages 7..12 are other overlay drawers, run as ROM code on both sides)
        for kind in (0, 3):
            for pg in range(14):
                gc('pg_page', c, args=[a0], pokes=[(MODE, 4, 1), (KIND, 4, kind), (STATI + 4 * kind, 4, pg), (TRK, 1, 2)],
                   note='kind %d page %d' % (kind, pg))
        # the TRACK row value strings: kind 4 (sub index), kind 5, odd forward / mirror tracks
        for kind in (0, 4, 5):
            for tv in (0, 1, 2, 7, 11, 12, 13, 20, 0x1C, -1, -2, -3):
                gc('pg_page', c, args=[a0], pokes=[(MODE, 4, 1), (KIND, 4, kind), (STATI + 4 * kind, 4, 1), (TRK, 1, tv), (SUB, 1, tv % 4)],
                   note='kind %d track %d' % (kind, tv))
        # the selector rows: angle +0x2C8 (hidden inside (0.698, 2.443); colour by < 1.5708) and alpha +0x2FC
        for k in (0, 1):
            for ang in (0.0, 0.698132, 1.0, 1.5708, 2.0, 2.44346, 3.14159, -1.0):
                for al in (0, 1, 0xFF):
                    gc('pg_page', c, args=[a0], pokes=[(MODE, 4, 1), (ROWS + 0x40 * k + 0x2C8, 4, _fw(ang)), (ROWS + 0x40 * k + 0x2FC, 1, al)],
                       note='row %d angle %s alpha %d' % (k, ang, al))
        gc('pg_page', c, args=[a0], pokes=fakepak() + [(MODE, 4, 1)], note='pak name')
        gc('pg_page', c, args=[a0], pokes=fakepak() + [(MODE, 4, 1), (KIND, 4, 0), (STATI, 4, 6), (TRK, 1, 3)], note='pak page 6')
        for tv in (0, 5, -2):
            gc('pg_page', c, args=[a0], pokes=[(MODE, 4, 1), (KIND, 4, 0), (STATI, 4, 6), (TRK, 1, tv)], note='page 6 track %d' % tv)

# ---- 0x803AA3D8 the RECORDS list ---------------------------------------------------------------------
LS = _gcaps(0x803AA3D8)
if LS:
    bases = [LS[0], LS[-1]]
    STR = ['A', 'SHORTNOTE', 'WWWWWWWWWWWWWWWWWWWW', 'MMMMMMMMMMMMMM', 'B2', 'WIDEWIDEWIDEWIDEWIDE', 'x', 'NOTE7']
    for c in bases:
        # the dialogs
        for pak in (0, 1):
            for b in (0, 1, 2):
                gc('pg_list', c, pokes=(fakepak() if pak else []) + [(DLG_A, 1, 1), (DLG_B, 1, b)], note='erase dialog pak %d sel %d' % (pak, b))
            gc('pg_list', c, pokes=(fakepak() if pak else []) + [(DLG_C, 1, 1)], note='second dialog pak %d' % pak)
            gc('pg_list', c, pokes=(fakepak() if pak else []) + [(DLG_A, 1, 2), (DLG_C, 1, 2)], note='dialog flags 2 pak %d' % pak)
            # the dialog box width s16 0x803B8AD0 (overlay data) odd / negative: the signed halving's round-up path
            for wd in (-0x41, 0x41):
                gc('pg_list', c, pokes=(fakepak() if pak else []) + [(DLG_A, 1, 1), (0x803B8AD0, 2, wd)], note='erase dialog width %d pak %d' % (wd, pak))
                gc('pg_list', c, pokes=(fakepak() if pak else []) + [(DLG_C, 1, 1), (0x803B8AD0, 2, wd)], note='second dialog width %d pak %d' % (wd, pak))
        # rows: angle +8 (hidden inside (0.698, 2.443), colour < 1.5708), alpha +0x3C, kind +0
        for r in range(11):
            for ang, al in ((0.0, 0xFF), (1.0, 0xFF), (3.0, 0xFF), (0.0, 0), (1.5708, 0x80)):
                gc('pg_list', c, pokes=[(ROWS + 0x40 * r + 8, 4, _fw(ang)), (ROWS + 0x40 * r + 0x3C, 1, al)], note='row %d angle %s alpha %d' % (r, ang, al))
        for r in (0, 1, 4):
            for kind in (9, 11, 0, 3):
                gc('pg_list', c, pokes=[(ROWS + 0x40 * r, 4, kind), (ROWS + 0x40 * r + 8, 4, 0), (ROWS + 0x40 * r + 0x3C, 1, 0xFF)], note='row %d kind %d' % (r, kind))
        # row 2: the note-count text by 0x803BA830[player] + 4
        for p in (0, 1, 3):
            for n in (-4, -3, -2, -1, 0, 1, 5):
                gc('pg_list', c, pokes=[(CTL, 1, p), (NCNT + 4 * p, 4, n), (ROWS + 0x80 + 8, 4, 0), (ROWS + 0x80 + 0x3C, 1, 0xFF)],
                   note='row 2 player %d count %d' % (p, n))
        # rows 3..10 with notes: RAM list (no pak) and the pak list walked from the cursor
        vis = []
        for r in range(11):
            vis += [(ROWS + 0x40 * r + 8, 4, 0), (ROWS + 0x40 * r + 0x3C, 1, 0xFF)]
        ctls = [0, 1, 0, 0, 2, 0, 0, 3]
        q, links = notes(ctls, STR)
        for p in (0, 1, 2, 3):
            gc('pg_list', c, pokes=vis + q + [(NOTES, 4, links[0]), (CTL, 1, p)], note='RAM notes player %d' % p)
        gc('pg_list', c, pokes=vis + q + [(NOTES, 4, 0), (CTL, 1, 0)], note='RAM notes empty')
        for cur in (3, 5, 10):
            for sel in (0, 3, 7):
                for p in (0, 3):
                    gc('pg_list', c, pokes=vis + q + [(PAK, 4, links[sel]), (CUR, 4, cur), (CTL, 1, p)], note='pak notes from %d cursor %d player %d' % (sel, cur, p))
        # the cursor marker (rows 3..10 = 0x803BA808): angle 0x803B6270, alpha 0x803B62A4
        for cur in (2, 3, 6, 10, 11):
            for ang, al in ((0.0, 0xFF), (1.0, 0xFF), (3.0, 0x40), (0.0, 0), (2.5, 0xFF)):
                gc('pg_list', c, pokes=vis + q + [(NOTES, 4, links[0]), (CUR, 4, cur), (0x803B6270, 4, _fw(ang)), (0x803B62A4, 1, al)],
                   note='marker cursor %d angle %s alpha %d' % (cur, ang, al))
