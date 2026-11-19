"""Seeds for ui_box_create (0x800B3B4C): the paths the sessions never take. Every recorded call finds group 0 free and gets the corners in order. Entry only
(seed_cases.py); the reference records the result.

Each seed is a recorded call (the first of the `battle` and `menu_video` recordings under $DC_CASES) moved to another first free group: the groups below it hold the
active byte, and every address and value that points into group 0 (the call's own words, the words of NewBlit and ui_box_move that mention it, their arguments) is
shifted by 32 bytes per group. Also: all 16 groups active (no free group: no callee runs, the position after the table is returned) and the corners given in reverse
order on either axis."""
import glob
import os

TABLE = 0x00116DE4        # physical base of the 16 groups of 32 bytes
STRIDE = 32
ACTIVE = 0x01000000       # word 0 of a group: the active byte is its high byte


def _recorded(D):
    root = os.environ.get('DC_CASES', '/tmp/native-r2-B8/cases')
    out = []
    for s in ('battle', 'menu_video'):
        for f in sorted(glob.glob(os.path.join(root, s, '800B3B4C.dcc'))):
            r = D.read(f)
            if r:
                out.append(r[0])
    return out


def _sh(j):
    lo, hi = TABLE, TABLE + STRIDE
    a_ = lambda a: a + STRIDE * j if lo <= (a & 0x1FFFFFFF) < hi else a
    v_ = lambda v: v + STRIDE * j if (lo | 0x80000000) <= v < (hi | 0x80000000) else v
    return a_, v_


def _kids(c, j):
    a_, v_ = _sh(j)
    out = []
    for k in c['kids']:
        out.append({'addr': k['addr'], 'args': [(kd, v_(b & 0xFFFFFFFF)) for kd, b in k['args']], 'ret': k['ret'],
                    'chg': [(a_(a), v_(v)) for a, v in k['chg']], 'in': [(a_(a), v_(v)) for a, v in k['in']]})
    return out


def _from(c, j, swap_x=False, swap_y=False):
    a_, v_ = _sh(j)
    words = {}
    for a, e, x in c['w']:
        words[a_(a) | 0x80000000] = v_(e)
    for g in range(j):
        words[(TABLE + STRIDE * g) | 0x80000000] = ACTIVE
    args = [b & 0xFFFFFFFF for _, b in c['args']]
    if swap_x:
        args[0], args[2] = args[2], args[0]
    if swap_y:
        args[1], args[3] = args[3], args[1]
    return {'args': args, 'words': words, 'kids': _kids(c, j)}


def seeds(D):
    recs = _recorded(D)
    out = []
    for c in recs[:2]:
        for j in (1, 2, 8, 15):
            out.append(_from(c, j))
        out.append(_from(c, 0, swap_x=True))
        out.append(_from(c, 0, swap_y=True))
        out.append(_from(c, 3, swap_x=True, swap_y=True))
    # no free group
    c = recs[0]
    out.append({'args': [b & 0xFFFFFFFF for _, b in c['args']],
                'words': {(TABLE + STRIDE * g) | 0x80000000: ACTIVE for g in range(16)}, 'kids': []})
    return out
