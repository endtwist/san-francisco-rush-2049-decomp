"""Seeds for race_stats_commit (0x800F56E0): one to four human players on the tracks 0, 2 and 5 with the high-track byte clear and set (the table and commit
indices shift by 6 and 19); the five stored best lap times and the five stored best mean times (profile record and session record: 10, 20, 30, 40 and an empty
entry, or all empty) with lap counts 0 .. 4 whose times land below / between / above them (insertion at every position 0 .. 4 of both lists); the finished byte
(+239) and the place byte (+238) of the player's car from 0 to 3 and the car count 1 .. 4 (every branch of the first / second / third place counters), the
elimination rule byte and the total laps equal or not to the player's lap count, a profile note present or not (the handle words of the rank lists are only set
with a note), and the cases that stop early or point an unset handle at default_car[port]. The call is profile_stats_commit once per processed player (registry
call: the declared log). Entry only; the reference records the result (seed_cases.py)."""
import r3_u4_stats as S
import r3_u4_prof as P

TEMPLATE = {'addr': 0x800F56E0, 'sym': b'game/race/race_stats_commit.c', 'ret': 'v', 'sp': 0x8081A538}
GTAB, LAPS, LAPT, IDS, PLACES = 0x80150F88, 0x80144018, 0x80149A78, 0x80151690, 0x80151AC0
NUMCARS, ELIM, TOTAL = 0x80152744, 0x80142760, 0x80152734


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
                        empty = (k % 7 == 3)
                        stored = [10.0, 20.0, 30.0, 40.0, 0.0] if not empty else [0.0] * 5
                        for i in range(5):
                            for base in (4, 24):                       # best lap times (+4) and best means (+24) of the record
                                v = S.f32(stored[i] * (1.5 if base == 24 else 1.0))
                                S.bput(w, 140 + 96 * table + base + 4 * i, v, 4)
                                w[GTAB + 96 * table + base + 4 * i] = v
                        S.bput(w, 140 + 96 * table + 64, S.f32(3.5), 4)
                        w[GTAB + 96 * table + 64] = S.f32(3.5)
                        S.bput(w, 140 + 96 * table + 88, 1000 * (k % 9), 4)      # a distance word the sum stays inside u32 with
                        w[GTAB + 96 * table + 88] = 1000 * (k % 11)
                        for off in (68, 70, 72, 74, 76, 78, 80, 82):
                            S.bput(w, 140 + 96 * table + off, 100 + off, 2)
                            S.put(w, GTAB + 96 * table + off, 100 + off, 2)
                        S.put(w, NUMCARS, 1 + (k % 4), 1)
                        S.put(w, ELIM, 1 if k % 3 == 0 else 0, 1)
                        S.put(w, TOTAL, 1 + (k % 4), 2)
                        for i in range(6):
                            c = S.GAME_CAR + 952 * i
                            S.put(w, c + 0xEF, 0 if (k % 5 == 0 and i == 1) else 1, 1)
                            S.put(w, c + 0xEE, (i + pos + k) % 4, 1)
                        for i in range(4):
                            S.put(w, LAPS + i, (i + pos) % 5, 1)
                            for s in range(8):
                                base = [5.0, 15.0, 25.0, 35.0, 45.0, 99.0][(pos + s + i) % 6]
                                w[LAPT + 32 * i + 4 * s] = S.f32(base + 0.25 * s)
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
