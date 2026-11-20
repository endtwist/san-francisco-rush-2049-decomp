"""Seeds for profile_coins_commit (0x800CD798): the track modes 0-5 and 19-24 (both copies of the block are marked), the stunt modes 14-17 and the modes that
do nothing (6-13, 18, 25-31), two data patterns each. Entry only; the reference records the result (seed_cases.py)."""
import r3_u4_prof as P

TEMPLATE = {'addr': 0x800CD798, 'sym': b'game/save/profile_coins_commit.c', 'ret': 'v', 'sp': 0x8081A538}


def seeds(D):
    out = []
    for mode in list(range(0, 32)):
        for salt in (0, 1):
            w, nh = P.scene(salt=salt * 9 + mode, k=(mode + salt) % 16, port=salt, fil=(mode * 3 + salt) % 16)
            kids = []
            if mode < 6 or 19 <= mode < 25:
                m = mode - 19 if mode >= 19 else mode
                rec, cp = 140 + m * 96, 716 + m * 96
                kids = P.chk(D, rec + 4, 92) + P.marks(D, nh, rec, 1) + P.marks(D, nh, rec + 92, 2) + P.marks(D, nh, cp, 1) + P.marks(D, nh, cp + 92, 2)
            elif 14 <= mode < 18:
                rec = 396 + mode * 64
                kids = P.chk(D, rec + 4, 60) + P.marks(D, nh, rec, 1) + P.marks(D, nh, rec + 60, 2)
            out.append({'args': [P.H, mode], 'words': w, 'kids': kids})
    return out
