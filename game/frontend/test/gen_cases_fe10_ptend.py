# gen_cases_fe10_ptend.py — cases of game/frontend/fe10_ptend.c (batch 14 post-race ports, references/front-end-screens.md); exec'd by
# gen_cases_fe10.py with its globals (case, d, out).
#
# Base states: real emulator entry captures (dumps/b13a/emucap.py: the cov10 sessions race1p, circuit, ghost, stunt,
# battle2p from power-on with pad input only, the harvest10 capture core): the 8 MB RDRAM at the function's entry +
# its register file, linked under unique names in dumps/b13a/ptend/caps/ (<session>_f<ADDR>_<k>.bin.gz). The message
# box 0x800B438C has no entry capture: it runs on the end-of-race captures of the other three (the state it is drawn
# in: race end / stunt end / battle end). Designed perturbations on top.
import os as _os
import struct as _st
_PEC = _os.path.join(_os.path.dirname(_os.path.abspath(__file__)), '../../../dumps/b13a/ptend/caps')


def _ecaps(addr):
    if not _os.path.isdir(_PEC):
        return []
    return sorted(f[:-7] for f in _os.listdir(_PEC) if f.endswith('.bin.gz') and ('_f%08X_' % addr) in f)


def _eregs(cap):
    r = {}
    for l in open(_os.path.join(_PEC, cap + '.regs')):
        k, v = l.split()
        r[k] = int(v, 16) & 0xFFFFFFFF
    return r


def ec(fn, cap, args=None, pokes=None, stubs=None, note=''):
    case(fn, 'fx:x', args=args, pokes=pokes, stubs=stubs, note=note or cap)
    out[-1] = out[-1].replace(d('fx:x'), '${DUMPS}/b13a/ptend/caps/%s.bin.gz' % cap, 1)


NPL = 0x8014A108


def _recs(cap, n=4):
    """player records 1..n-1 get player 0's profile pointer (+0x48; the dumps hold one human player)"""
    import gzip
    with gzip.open(_os.path.join(_PEC, cap + '.bin.gz')) as f:
        f.seek(0x14A160)
        w = _st.unpack('>I', f.read(4))[0]
    return [(0x8014A160 + 0x4C * k, 4, w) for k in range(1, n)]

# ---- 0x800B438C message box ------------------------------------------------------------------------------
FLAG, CTL, STATE, BOX, XY = 0x80117350, 0x8015698C, 0x801170FC, 0x8011734C, 0x80117280
_mb = [c for a in (0x80104704, 0x80102448, 0x80101904, 0x8010BC84) for c in _ecaps(a)[:2]]
for c in _mb:
    ec('end_msg', c, note='as captured ' + c)
if _mb:
    b = _mb[0]
    for st in range(0, 11):
        ec('end_msg', b, pokes=[(STATE, 4, st)], note='state %d' % st)
    for ctl in (0, 1, 3):
        ec('end_msg', b, pokes=[(FLAG, 1, 1), (CTL, 4, ctl)], note='controller %d removed' % ctl)
        ec('end_msg', b, pokes=[(STATE, 4, 2), (CTL, 4, ctl)] + _recs(b), note='player %d paused' % ctl)
    # the box already created (handle 0x80116DE4, as in the rumble / pakhotplug2 captures): moved, not created
    for st in (1, 6, 7):
        ec('end_msg', b, pokes=[(STATE, 4, st), (BOX, 4, 0x80116DE4)], note='box exists, state %d' % st)
    # the string width as a signed value: a negative width (callee stubbed on both sides) takes the
    # rounding fix-up of w / 2
    for wv in ('FFFFFFF1', 'FFFFFFF0', '80000001', '7FFFFFFF', '1'):
        ec('end_msg', b, pokes=[(STATE, 4, 1)], stubs=['800B3FA4:%s/2' % wv], note='width 0x%s' % wv)
    ec('end_msg', b, pokes=[(FLAG, 1, 0xFF)], note='flag -1')
    for x, y in ((0, 0), (-5, 300), (0x7FFF, -0x8000)):
        ec('end_msg', b, pokes=[(XY, 2, x), (XY + 2, 2, y)], note='at %d,%d' % (x, y))
        ec('end_msg', b, pokes=[(XY, 2, x), (XY + 2, 2, y), (STATE, 4, 6)], note='hidden at %d,%d' % (x, y))
    # the box already created: no 0x800B3B4C, the existing handle is moved
    for c in _mb[1:4]:
        ec('end_msg', c, pokes=[(STATE, 4, 1)], note='state 1 ' + c)

# ---- 0x80104704 high-score name entry (player in s5) ------------------------------------------------------
HS = 0x80104704
_hc = _ecaps(HS)
for c in _hc:
    ec('end_hs', c, args=[_eregs(c).get('r21', 0)])
if _hc:
    b = _hc[0]
    p0 = _eregs(b).get('r21', 0)
    for cur in (-4, -3, -2, -1, 0, 1, 8, 9, 17, 0x35, 0x36, 0x7FFF):
        ec('end_hs', b, args=[p0], pokes=[(0x80144010 + 2 * p0, 2, cur)], note='cursor %d' % cur)
    for p in (0, 1, 2, 3):
        for lay in (0, 1, 2):
            ec('end_hs', b, args=[p], pokes=[(0x80151AD0, 2, lay), (0x80144010 + 2 * p, 2, p - 3)], note='player %d layout %d' % (p, lay))
    for x, y in ((0, 0), (-100, 400), (0x7FFF, 0x7FF0)):
        ec('end_hs', b, args=[p0], pokes=[(0x801148E8 + 0x30 * 1 + 12 * p0 - 0x28, 2, x), (0x801148E8 + 0x30 * 1 + 12 * p0 - 0x2E, 2, y),
                                          (0x80151AD0, 2, 1)], note='at %d,%d' % (x, y))

# ---- 0x80102448 stunt results table ----------------------------------------------------------------------
SR = 0x80102448
_sc = _ecaps(SR)
for c in _sc:
    ec('end_stunt', c)
if _sc:
    b = _sc[0]
    for n in (-2, -1, 0, 1, 2, 3, 4, 5, 6):
        # players 5 / 6: the colour table s32 0x801146A8 [c] has 5 entries; the extra columns get colour 1
        ec('end_stunt', b, pokes=[(NPL, 2, n)] + _recs(b, 7) + [(0x801146A8 + 4 * c, 4, 1) for c in (5, 6) if n >= 5],
           note='players %d' % n)
    for k, v in enumerate((0, 1, -1, 0x7FFFFFFF, -0x80000000, 12345)):
        ec('end_stunt', b, pokes=[(NPL, 2, 3)] + _recs(b, 5) + [(0x80151FD4 + 0x78 * q, 4, v + q) for q in range(1, 5)]
           + [(0x80151FC8 + 0x78 * q, 4, v - q) for q in range(1, 5)]
           + [(0x80152002 + 0x78 * q + 2 * r, 2, (v >> 4) + r) for q in range(1, 5) for r in range(3, 13)], note='values %d' % v)

# ---- 0x80101904 battle results table ---------------------------------------------------------------------
BR = 0x80101904
_bc = _ecaps(BR)
for c in _bc:
    ec('end_battle', c)
ROWS, ORD, TEAM = 0x80152744, 0x80143F53, 0x8012E67C
if _bc:
    b = _bc[0]
    R4 = _recs(b)
    for r in (-2, -1, 0, 1, 2, 3, 5):
        ec('end_battle', b, pokes=[(ROWS, 1, r)] + R4 + [(ORD + k, 1, k & 3) for k in range(1, 8)], note='rows %d' % (r + 1))
    # teams 0..3 tint the boxes; other values none (players 0: every name row is a DRONE row, whose colour
    # does not index the team colour table)
    for t in (0, 1, 2, 3):
        ec('end_battle', b, pokes=[(ROWS, 1, 2), (TEAM + 0, 1, t), (TEAM + 1, 1, (t + 1) & 3)] + R4, note='teams %d' % t)
    for t in (4, -1, 0x7F):
        ec('end_battle', b, pokes=[(ROWS, 1, 2), (TEAM + 0, 1, t), (TEAM + 1, 1, t), (NPL, 2, 0)], note='teams %d, no players' % t)
    for v in (0, 1, 2, 3, 5, -1):
        for n in (0, 1, 2, 4):
            if 0 <= v < n or v >= n:
                ec('end_battle', b, pokes=[(ROWS, 1, 1), (ORD + 1, 1, v), (NPL, 2, n)] + R4, note='row 1 player %d of %d' % (v, n))
    for e in (0, 5, -5, 127, -128):
        ec('end_battle', b, pokes=[(ROWS, 1, 1), (ORD + 1, 1, 0), (NPL, 2, 3)] + R4
           + [(0x80149428 + 4 * k, 1, (e + k) & 0xFF) for k in range(4)], note='kills %d' % e)

# ---- batch 14 additions after the first mutation run: values the captures hold as zero / empty ------------
def _str(addr, s):
    return [(addr + i, 1, ord(ch)) for i, ch in enumerate(s)] + [(addr + len(s), 1, 0)]


if _hc:
    b = _hc[0]
    # the name typed so far (13-byte slots 0x80143A50 + 13 p): empty in every capture (nothing typed yet)
    for p, nm in ((0, 'A'), (0, 'WXYZ.:<>'), (1, 'JOSH'), (3, 'Q1')):
        ec('end_hs', b, args=[p], pokes=_str(0x80143A50 + 13 * p, nm) + [(0x80151AD0, 2, 1)], note='player %d typed %s' % (p, nm))
if _bc:
    b = _bc[0]
    R4 = _recs(b)
    # per-row player bytes, the player's car index (+1 of the record) and the car's s8 +0x2BBB: distinct values
    for base in (0, 1, 2):
        ec('end_battle', b, pokes=[(ROWS, 1, 3), (NPL, 2, 4)] + R4 + [(ORD + 1 + k, 1, (base + k) & 3) for k in range(4)]
           + [(0x8014A118 + 0x4C * k, 1, (3 - k + base) & 3) for k in range(4)]
           + [(0x80152BBB + 0x3B8 * k, 1, 10 * k + base + 1) for k in range(4)]
           + [(0x80149428 + 4 * k + j, 1, (7 * k + 3 * j + base) & 0xFF) for k in range(4) for j in range(4)],
           note='distinct rows / cars / scores, base %d' % base)
