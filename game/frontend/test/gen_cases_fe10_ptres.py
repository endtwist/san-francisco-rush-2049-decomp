# gen_cases_fe10_ptres.py — cases of gamecore/frontend/fe10_ptres.c (lane b13a, docs/095); exec'd by gen_cases_fe10.py
# with its globals (case, d, out).
#
# Base states: real emulator entry captures of each function (dumps/b13a/emucap.py: the cov10 sessions race1p, ghost,
# circuit, pakcreate, battle2p, stunt, rumble from power-on with pad input only, the harvest10 capture core): the 8 MB
# RDRAM at the function's entry + its register file. Linked under unique names in dumps/b13a/ptres/caps/
# (<session>_f<ADDR>_<k>.bin.gz; the oracle caches dumps by basename). Designed perturbations on top.
import os as _os
_PTC = _os.path.join(_os.environ.get('DUMPS') or _os.path.join(_os.path.dirname(_os.path.abspath(__file__)), '../../../dumps'),
                     'b13a/ptres/caps')


def _caps(addr):
    if not _os.path.isdir(_PTC):
        return []
    return sorted(f[:-7] for f in _os.listdir(_PTC) if f.endswith('.bin.gz') and ('_f%08X_' % addr) in f)


def _regs(cap):
    r = {}
    for l in open(_os.path.join(_PTC, cap + '.regs')):
        k, v = l.split()
        r[k] = int(v, 16) & 0xFFFFFFFF
    return r


def pc(fn, cap, args=None, pokes=None, stubs=None, note=''):
    case(fn, 'fx:x', args=args, pokes=pokes, stubs=stubs, note=note or cap)
    out[-1] = out[-1].replace(d('fx:x'), '${DUMPS}/b13a/ptres/caps/%s.bin.gz' % cap, 1)


# ---- 0x80100E58 results_standings_race_draw ----------------------------------------------------------
RS = 0x80100E58
NPL, MODE, ONECOL, CIRC = 0x8014A108, 0x8014A110, 0x801543CA, 0x801543D4
ORDER, LAPS, DONE = 0x80143F53, 0x80144018, 0x80152734
for c in _caps(RS):
    pc('res_race', c)
_rc = _caps(RS)
if _rc:
    b = _rc[0]
    for n in (0, 1, 2, 3, -1):
        pc('res_race', b, pokes=[(NPL, 2, n)], note='players %d' % n)
    for m in (0, 2, 3, 5):
        for oc in (0, 1, 2):
            pc('res_race', b, pokes=[(MODE, 4, m), (ONECOL, 2, oc)], note='mode %d one-col %d' % (m, oc))
    for flag in (0, 1, -1):
        pc('res_race', b, pokes=[(MODE, 4, 3), (ONECOL, 2, 0), (0x80152907 + 0x3B8 * 2, 1, flag), (CIRC, 1, 2)],
           note='circuit, car 2 flag %d' % flag)
    # s8 0x80143F53 [row] = the player shown in that row: it tints the row's boxes (0 blue, 1 red, 2 yellow,
    # 3 green, other none) and picks the name; >= players: colour 4 and the string 0x8012031C (no record read)
    for p in (0, 1, 2, 3, 4, -1, 0x7F):
        pc('res_race', b, pokes=[(ORDER + 1, 1, p)], note='row 1 shows player %d' % p)
    # laps done / not done, best lap set / unset, times at the conversion edges
    for p in range(2):
        for lp in (0, 1, 3, 0xFF):
            for dn in (0, 3):
                pc('res_race', b, pokes=[(ORDER + 1, 1, p), (LAPS + p, 1, lp), (DONE, 2, dn)], note='p%d laps %d done %d' % (p, lp, dn))
    import struct as _st
    for t in (0.0, 59.999, 60.0, 61.5, 3599.9, 0.0005, -0.5, -3.0, -120.0, -1e5, 1e6, 2147483.5):
        w = _st.unpack('>I', _st.pack('>f', t))[0]
        pc('res_race', b, pokes=[(ORDER + 1, 1, 0), (LAPS, 1, 3), (DONE, 2, 3), (0x80152908, 4, w), (0x80144DA8, 4, w)],
           note='time %s' % t)

# ---- 0x80102F30 results_laptimes_draw (a0 = the blit; state u32 0x80138870 1 standings / 2 lap table by mode) ----
LP = 0x80102F30
_lc = _caps(LP)
for c in _lc:
    pc('res_lap', c, args=[_regs(c).get('r4', 0)])
if _lc:
    b = _lc[0]; a0 = _regs(b).get('r4', 0)
    for st in (0, 1, 2, 3):
        for m in (0, 1, 2, 3, 4, 5, 6, 7):
            pc('res_lap', b, args=[a0], pokes=[(0x80138870, 4, st), (MODE, 4, m)], note='st %d mode %d' % (st, m))
    for n in (0, 1, 3):
        for dn in (0, 1, 3, 5):
            pc('res_lap', b, args=[a0], pokes=[(0x80138870, 4, 2), (MODE, 4, 0), (NPL, 2, n), (DONE, 2, dn)], note='lap table players %d laps %d' % (n, dn))
    for lp in (0, 1, 2, 3, 0xFF):
        pc('res_lap', b, args=[a0], pokes=[(0x80138870, 4, 2), (MODE, 4, 0), (NPL, 2, 1), (DONE, 2, 3), (0x8014A118, 1, 1), (LAPS + 1, 1, lp)], note='p1 laps %d' % lp)
# float -> integer conversions at their edges (cvt.w.s invalid: >= 2^31 via the 2^31-subtract path, >= 2^32 -> -1,
# negative -> -1), for every time cell of both drawers
import struct as _st2
_TE = (3e6, 5e6, 2.2e9, 3e9, 5e9, 1.5e11, 3e11, -1e10, float('inf'), float('nan'))
def _w(t): return _st2.unpack('>I', _st2.pack('>f', t))[0]
if _rc:
    for t in _TE:
        pc('res_race', _rc[0], pokes=[(ORDER + 1, 1, 0), (LAPS, 1, 3), (DONE, 2, 3), (0x80152908, 4, _w(t)), (0x80144DA8, 4, _w(t))],
           note='time edge %s' % t)
    for n in (-2, -3, 0x7FFF):
        pc('res_race', _rc[0], pokes=[(NPL, 2, n)], note='players %d' % n)
if _lc:
    for t in _TE + (0.0, 61.5, -0.5):
        pc('res_lap', _lc[0], args=[a0], pokes=[(0x80138870, 4, 2), (MODE, 4, 0), (NPL, 2, 1), (DONE, 2, 3), (0x8014A118, 1, 0),
           (LAPS, 1, 3), (0x80152908, 4, _w(t)), (0x80144DA8, 4, _w(t))] + [(0x80149A4C + 32 + 4 * k, 4, _w(t)) for k in range(3, 6)],
           note='lap time edge %s' % t)
    for dn in (-2, -3, -4):
        pc('res_lap', _lc[0], args=[a0], pokes=[(0x80138870, 4, 2), (MODE, 4, 0), (DONE, 2, dn)], note='laps %d' % dn)
    for n in (-1, -2):
        pc('res_lap', _lc[0], args=[a0], pokes=[(0x80138870, 4, 2), (MODE, 4, 0), (NPL, 2, n)], note='players %d' % n)
