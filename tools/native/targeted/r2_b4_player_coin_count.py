"""Seeds for player_coin_count (0x800B78F0): the sessions' 4 distinct calls all have track mode 0 and a zero coin word, so the mode ranges
(0..5 the track records, 14..17 the stunt records, everything else zero), their limits 5/6 and 13/14 and 17/18, the lane masks (0, 1, other),
the missing resource (returns 16) and the default profile slot of a player without a handle are targeted. The template is a recorded call
(DC_CASES); a seed sets the track mode, writes distinct 16-bit coin patterns into every track and stunt record of the profile and declares
the unl_bitcount call (the callee's argument is the masked coin word the function must pass). Entry only (seed_cases.py).
"""
import glob
import os
import copy
import r2_b4_lib as L
import dcc_lib as D

TEMPLATE = {'addr': 0x800B78F0, 'sym': b'', 'ret': 'i'}
TRACK = 0x8014978C
PLAYERS = 0x8014A118
SLOTS = 0x80146150


def template():
    for f in sorted(glob.glob(os.path.join(os.environ.get('DC_CASES', ''), '*', '800B78F0.dcc'))):
        if '/perturbed/' in f or '/targeted/' in f:
            continue
        for c in D.read(f):
            if len(c['kids']) == 1:
                return c
    raise SystemExit('no recorded call of player_coin_count')


def coin(m):
    return (0x0F0F ^ (m * 0x1111) ^ (0x00A0 << (m % 3))) & 0xFFFF


def seeds(_):
    t = template()
    base = {(w[0] | 0x80000000): w[1] for w in t['w']}
    handle = base[PLAYERS + 72]
    obj = base[handle]
    res = base[obj + 44]
    fields = base[res]
    out = []

    def one(mode, lane, index=0, nores=False, nohandle=False, selector=1):
        words = dict(base)
        words[TRACK] = (mode & 0xFF) << 24
        p = PLAYERS + 76 * index
        words[p] = selector << 16
        if nohandle:
            words[p + 72] = 0
            slot = SLOTS + 4 * selector
            words[slot] = obj
        else:
            words[p + 72] = handle
        if nores:
            words[obj + 44] = 0
        for m in range(6):
            words[fields + 140 + 96 * m + 0x5C] = coin(m) << 16
        for m in range(14, 18):
            words[fields + 396 + 64 * m + 0x3C] = coin(m) << 16
        kids = []
        if 0 <= mode < 6:
            bits = coin(mode)
        elif 14 <= mode < 18:
            bits = coin(mode)
        else:
            bits = 0
        if 0 <= mode < 6 and nores:
            pass
        else:
            if lane != 0:
                bits &= 0xFF00 if lane == 1 else 0xFF
            kids.append(D_.kid(0x800B78A4, [bits, 16], bin(bits & 0xFFFF).count('1')))
        return {'args': [index, lane], 'words': words, 'kids': kids}

    global D_
    D_ = D
    for mode in (0, 1, 3, 5, 6, 7, 13, 14, 15, 17, 18, 19, -1):
        for lane in (0, 1, 2, 7):
            out.append(one(mode, lane))
    for mode in (0, 4):
        out.append(one(mode, 1, nores=True))
        out.append(one(mode, 0, nores=True))
    for index, sel in ((1, 0), (2, 2), (3, 3)):
        for mode in (0, 14):
            out.append(one(mode, 1, index=index, nohandle=True, selector=sel))
    return out
