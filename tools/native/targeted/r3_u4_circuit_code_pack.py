"""Seeds for circuit_code_pack (0x800F45F8): the result bytes of 6 racers (4 with two humans), the current player 0 and 1 (bytes swapped for 1), the slot counter
0, 2 and 5, the session length below / at the stats threshold (0x80154640), a session in mode 3 or not, and in mode 3 the placing of the player(s)
0..4 (one human: the first player's; two: the better of the two), the session level 0, 1, 3, 5 and the score gap between first and second place 3, 10, 25 (the
level thresholds). The calls are circuit_session_rebuild, circuit_stats_add (when the length reaches the threshold) and pak_note_block_checksum_update
(registry calls: the declared log). Entry only; the reference records the result (seed_cases.py)."""
import r3_u4_stats as S
import r3_u4_prof as P

TEMPLATE = {'addr': 0x800F45F8, 'sym': b'game/save/circuit_code_pack.c', 'ret': 'v', 'sp': 0x8081A538}
CUR, RANK, THR, RIDX, VALUES = 0x801543D4, 0x80154450, 0x80154640, 0x80154628, 0x8081A600
REBUILD, STATS, UPDATE = 0x800F34D8, 0x800F43B8, 0x800CD748


def places(b, nh):
    """six placings (a permutation of 0..5): player 0 at b; with two humans player 1 at a worse place"""
    rest = [p for p in range(6) if p != b]
    out = [b] + rest
    return out


def seeds(D):
    out = []
    combos = []
    for nh in (1, 2):
        for cur in (0, 1):
            for best in range(5):
                for level in (0, 1, 3, 5):
                    for diff in (3, 10, 25):
                        combos.append((nh, cur, best, level, diff, 3, 0, 0))
    for nh in (1, 2):
        for cur in (0, 1):
            for ridx in (0, 2, 5):
                for length in (0, 3):
                    combos.append((nh, cur, 1, 1, 10, 0, ridx, length))
    for k, (nh, cur, best, level, diff, mode, ridx, length) in enumerate(combos):
        w = S.scene(nh, 0, k, (1, 1, 1, 1), (1, 1, 1, 1))
        S.put(w, CUR, cur, 1)
        S.bput(w, 1787, level, 1)
        S.bput(w, 1788, mode, 1)
        S.bput(w, 1789, length, 1)
        S.bput(w, 1796, S.f32(100.0 + k), 4)
        S.bfill(w, 1800, 54, k, 5)
        S.put(w, THR, 4, 1)
        S.put(w, RIDX, ridx, 1)
        pl = places(best, nh)
        if nh == 2:
            pl[1], pl[best + 1 if best + 1 < 6 else 0] = pl[best + 1 if best + 1 < 6 else 0], pl[1]
        for i in range(6):
            S.put(w, RANK + 76 * i, (i << 24) | (pl[i] << 16) | (1000 + 7 * i), 4)
        # the gap between the first and the second place
        for i in range(6):
            if pl[i] == 0:
                S.put(w, RANK + 76 * i + 2, 1000 + diff, 2)
            elif pl[i] == 1:
                S.put(w, RANK + 76 * i + 2, 1000, 2)
        for i in range(8):
            S.put(w, VALUES + i, (0x55 + 37 * i + k) & 0xFF, 1)
        kids = [D.kid(REBUILD, [])]
        if length + 1 >= 4:
            kids.append(D.kid(STATS, []))
        kids.append(D.kid(UPDATE, [S.DEFAULT_CAR + 4 * cur]))
        out.append({'args': [VALUES, ('f', S.f32(2.5 + k))], 'words': w, 'kids': kids})
    return out
