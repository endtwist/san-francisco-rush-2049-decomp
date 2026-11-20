"""Seeds for profile_obstacle_stats_accumulate (0x800F4B8C): no session calls it. The obstacle track (18) with one to four human players, race times
(the car records), finished and unfinished players (0x80144018 byte 1 or not), stored minimum zero / above / below the race time, the elimination rule set
and clear, and the cases that stop early or point an unset handle at default_car[port]. profile_stats_commit once per processed player (the declared
log). Entry only; the reference records the result (seed_cases.py)."""
import r3_u4_stats as S
import r3_u4_prof as P

TEMPLATE = {'addr': 0x800F4B8C, 'sym': b'game/render/profile_obstacle_stats_accumulate.c', 'ret': 'v', 'sp': 0x8081A538}
LAPS, ELIM, GSTAT = 0x80144018, 0x80142760, 0x801515F8


def seeds(D):
    out = []
    for n in (1, 2, 4):
        for salt in range(6):
            for variant in range(3):
                handles = [1, 1, 1, 1]
                loaded = [1, 1, 1, 1]
                if variant == 1 and n > 1:
                    loaded[n - 1] = 0
                if variant == 2:
                    handles[0] = 0
                w = S.scene(n, 18, salt, handles, loaded)
                S.cars(w, salt)
                S.bfill(w, 1644, 24, salt, 13)
                S.fill(w, GSTAT, 24, salt + 3, 11)
                minimum = [0.0, 30.0, 500.0][salt % 3]
                S.bput(w, 1644 + 4, S.f32(minimum), 4)
                w[GSTAT + 4] = S.f32(minimum)
                S.put(w, ELIM, salt % 2, 1)
                for i in range(4):
                    S.put(w, LAPS + i, 1 if (i + salt) % 2 == 0 else 0, 1)
                used = []
                for i in range(n):
                    if not loaded[i]:
                        break
                    used.append((S.DEFAULT_CAR + 4 * i, 18))
                out.append({'args': [], 'words': w, 'kids': S.kids(D, used)})
    return out
