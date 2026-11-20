"""Seeds for stunt_stats_add (0x800F4D94): one to four human players on the four stunt tracks (14 .. 17), the time limit 1, 3 and 60, stored maxima / rates
below and above the live ones (salt), and the cases that stop early: a player whose profile has no data link (nothing after the players before it) and an
unset handle (pointed at default_car[port]). The call is profile_stats_commit once per processed player (a registry call: the declared log).
Entry only; the reference records the result (seed_cases.py)."""
import r3_u4_stats as S
import r3_u4_prof as P

TEMPLATE = {'addr': 0x800F4D94, 'sym': b'game/audio/stunt_stats_add.c', 'ret': 'v', 'sp': 0x8081A538}
RULES, SCORES, GSTAT = 0x80140804, 0x80152038, 0x80151410


def seeds(D):
    out = []
    for n in (1, 2, 4):
        for mode in (14, 15, 16, 17):
            for salt in range(4):
                for variant in range(3):
                    handles = [1, 1, 1, 1]
                    loaded = [1, 1, 1, 1]
                    if variant == 1 and n > 1:
                        loaded[n - 1] = 0
                    if variant == 2:
                        handles[0] = 0
                    w = S.scene(n, mode, salt, handles, loaded)
                    S.put(w, RULES, [1, 3, 60][salt % 3], 4)
                    sel = mode - 14
                    S.bfill(w, 1292 + 64 * sel, 64, salt, 31)
                    S.fill(w, GSTAT + 64 * sel, 64, salt + 1, 17)
                    if salt % 2:
                        S.bput(w, 1292 + 64 * sel + 4, 0x7000, 4)          # stored maximum above the live one
                        S.put(w, GSTAT + 64 * sel + 8, 0x7000, 4)                 # stored rate above the live one
                    else:
                        S.bput(w, 1292 + 64 * sel + 4, 5, 4)
                        S.put(w, GSTAT + 64 * sel + 8, 5, 4)
                    for i in range(4):
                        live = SCORES + 120 * i
                        S.put(w, live + 8, 0x3000 + 17 * i, 4)
                        S.put(w, live + 20, 600 + 90 * i + 5 * salt, 4)
                        for j in range(10):
                            S.put(w, live + 72 + 2 * j, (j * 211 + i * 3 + salt) - (0 if j % 3 else 400), 2)
                    used = []
                    for i in range(n):
                        if not loaded[i]:
                            break
                        used.append((S.DEFAULT_CAR + 4 * i, mode))
                    out.append({'args': [], 'words': w, 'kids': S.kids(D, used)})
    return out
