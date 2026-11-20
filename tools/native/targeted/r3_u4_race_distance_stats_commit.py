"""Seeds for race_distance_stats_commit (0x800F54C0): no session calls it. One to four human players on the tracks 0, 3 and 5 with the high-track byte
(0x80152570) clear and set (the table and commit indices shift by 6 and 19), odometers of the car records, stored distances, the cases that stop
early (a player without a data link) and an unset handle (pointed at default_car[port]). profile_stats_commit once per processed player (the declared
log). Entry only; the reference records the result (seed_cases.py)."""
import r3_u4_stats as S
import r3_u4_prof as P

TEMPLATE = {'addr': 0x800F54C0, 'sym': b'game/race/race_distance_stats_commit.c', 'ret': 'v', 'sp': 0x8081A538}
GTAB = 0x80150F88


def seeds(D):
    out = []
    for n in (1, 2, 4):
        for mode in (0, 3, 5):
            for high in (0, 1):
                for salt in range(3):
                    for variant in range(3):
                        handles = [1, 1, 1, 1]
                        loaded = [1, 1, 1, 1]
                        if variant == 1 and n > 1:
                            loaded[n - 1] = 0
                        if variant == 2:
                            handles[0] = 0
                        w = S.scene(n, mode, salt, handles, loaded)
                        S.cars(w, salt)
                        S.put(w, S.HHIGH, high, 1)
                        table = mode + 6 * high
                        S.bput(w, 140 + 96 * table + 88, 123456 + 1000 * salt, 4)
                        w[GTAB + 96 * table + 88] = 777777 + 1000 * salt
                        used = []
                        for i in range(n):
                            if not loaded[i]:
                                break
                            used.append((S.DEFAULT_CAR + 4 * i, mode + 19 * high))
                        out.append({'args': [], 'words': w, 'kids': S.kids(D, used)})
    return out
