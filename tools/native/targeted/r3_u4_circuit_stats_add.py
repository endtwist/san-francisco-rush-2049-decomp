"""Seeds for circuit_stats_add (0x800F43B8): no session calls it. The current player (byte 0x801543D4) 0..3 with its handle set or unset (pointed at
default_car[port]), the circuit kind 0..3 (the byte at profile +1788), the placing byte 0, 1, 2, 3 and 5 of the ranking entry, the score halfword below and above the
stored best, the elimination rule set and clear, the stored best time zero / above / below the new one (the float at profile +1796). The call is
profile_circuit_commit (a registry call: the declared log). Entry only; the reference records the result (seed_cases.py).
The reference runs profile_circuit_commit for real (pak_note_mark_dirty, pak_dirty_mark under it): each player's slot gets its own Controller Pak note record
(the r3_u4_prof.py layout: note handle -> record {port +0x10, file +0x11, length +0x40, image slot +0x48} -> image), whose image is the player's profile body,
so the record the commit marks dirty lies inside the note image."""
import r3_u4_stats as S
import r3_u4_prof as P

TEMPLATE = {'addr': 0x800F43B8, 'sym': b'game/save/circuit_stats_add.c', 'ret': 'v', 'sp': 0x8081A538}
CUR, RANK, ELIM, GSTAT, COMMIT = 0x801543D4, 0x80154450, 0x80142760, 0x80151618, 0x800CD6E0
NOTE_SLOTS = 0x80300200        # one image slot word per player's note record


def notes(w):
    """the note record of each player's slot (pool entries 4..7), its image the player's profile body"""
    for i in range(4):
        k = 4 + i
        nh, n = P.POOL_H + 4 * k, P.POOL_N + 0x4C * k
        S.put(w, S.SLOTS + 48 * i + 8, nh, 4)
        S.put(w, nh, n, 4)
        S.put(w, n + 0x10, i, 1)
        S.put(w, n + 0x11, 2 + i, 1)
        S.put(w, n + 0x40, P.LEN, 4)
        S.put(w, n + 0x48, NOTE_SLOTS + 4 * i, 4)
        S.put(w, NOTE_SLOTS + 4 * i, S.body(i), 4)


def seeds(D):
    out = []
    for cur in (0, 1, 3):
        for kind in (0, 1, 2, 3):
            for place in (0, 1, 2, 3, 5):
                for salt in range(4):
                    w = S.scene(2, 0, salt, (1, 1, 1, 1) if salt != 3 else (0, 0, 0, 0))
                    notes(w)
                    S.put(w, CUR, cur, 1)
                    S.bput(w, 1788, kind, 1)
                    S.bfill(w, 1668, 112, salt, 41)
                    S.fill(w, GSTAT, 112, salt + 2, 43)
                    new_time = 61.5 + salt
                    stored = [0.0, 30.0, 99.0, 61.5][salt]
                    S.bput(w, 1796, S.f32(new_time), 4)
                    S.bput(w, 1668 + 28 * kind + 20, S.f32(stored), 4)
                    w[GSTAT + 28 * kind + 20] = S.f32(stored)
                    S.put(w, RANK + 76 * 0, (7 << 24) | (place << 16) | (350 + 100 * (salt % 2)), 4)
                    S.bput(w, 1668 + 28 * kind + 16, 400 if salt % 2 else 100, 2)
                    S.put(w, GSTAT + 28 * kind + 16, (400 if salt % 2 else 100) << 16, 4)
                    S.put(w, ELIM, salt % 2, 1)
                    handle = S.DEFAULT_CAR + 4 * cur
                    out.append({'args': [], 'words': w, 'kids': [D.kid(COMMIT, [handle, kind])]})
    return out
