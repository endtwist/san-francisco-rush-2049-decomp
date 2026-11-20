"""Seeds for race_stats_commit_mode2 (0x800F4FEC): one to four human players on the tracks 0, 2 and 5 with the high-track byte clear and set (the table and commit
indices shift by 6 and 19), an eligible and an ineligible car record (+239), the race time below / between / above the five stored best times and equal to
no entry (stored zero entries count as empty), insertion at every position 0 .. 4, lap counts 0 .. 4 with lap times, a profile note present or not (the handle words
of the rank list are only set with a note), and the cases that stop early or point an unset handle at default_car[port]. The call is profile_stats_commit once
per processed player (registry call: the declared log). Entry only; the reference records the result (seed_cases.py)."""
import r3_u4_stats as S
import r3_u4_prof as P

TEMPLATE = {'addr': 0x800F4FEC, 'sym': b'game/ai/race_stats_commit_mode2.c', 'ret': 'v', 'sp': 0x8081A538}
GTAB, LAPS, LAPT, IDS, PLACES = 0x80150F88, 0x80144018, 0x80149A78, 0x80151690, 0x80151AC0


def seeds(D):
    out = []
    k = 0
    for n in (1, 2, 4):
        for mode in (0, 2, 5):
            for high in (0, 1):
                for pos in range(6):
                    for variant in range(3):
                        k += 1
                        if k % 2 and pos in (1, 3) and variant == 0:
                            continue
                        handles = [1, 1, 1, 1]
                        loaded = [1, 1, 1, 1]
                        if variant == 1 and n > 1:
                            loaded[n - 1] = 0
                        if variant == 2:
                            handles[0] = 0
                        w = S.scene(n, mode, k, handles, loaded)
                        S.cars(w, k)
                        S.put(w, S.HHIGH, high, 1)
                        table = mode + 6 * high
                        # stored best times 10, 20, 30, 40 and 0 (empty), for the profile record and the session record
                        for i in range(5):
                            t = [10.0, 20.0, 30.0, 40.0, 0.0][i]
                            S.bput(w, 140 + 96 * table + 44 + 4 * i, S.f32(t), 4)
                            w[GTAB + 96 * table + 44 + 4 * i] = S.f32(t)
                        # the race time of the player's car: position `pos` of the list (5: past the empty entry's neighbour, 0 .. 4 inserts there)
                        times = [5.0, 15.0, 25.0, 35.0, 45.0, 99.0]
                        for i in range(6):
                            c = S.GAME_CAR + 952 * i
                            w[c + 0xF0] = S.f32(times[(pos + i) % 6])
                            S.put(w, c + 0xEF, 0 if (k % 5 == 0 and i == 1) else 1, 1)
                        for i in range(4):
                            S.put(w, LAPS + i, (i + pos) % 5, 1)
                            for s in range(8):
                                w[LAPT + 32 * i + 4 * s] = S.f32(60.0 + 0.5 * s + i)
                        for i in range(15):
                            S.put(w, PLACES + i, (i * 3 + k) % 4, 1)
                        for i in range(15):
                            S.put(w, IDS + 60 * table + 4 * i, 100 + i, 4)
                        for i in range(4):
                            S.put(w, S.SLOTS + 48 * i + 8, (P.POOL_H + 4 * 3) if (k + i) % 3 else 0, 4)
                        used = []
                        for i in range(n):
                            if not loaded[i]:
                                break
                            used.append((S.DEFAULT_CAR + 4 * i, mode + 19 * high))
                        out.append({'args': [], 'words': w, 'kids': S.kids(D, used)})
    return out
