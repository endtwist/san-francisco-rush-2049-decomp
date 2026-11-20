"""Seeds for profile_battle_stats_accumulate (0x800F497C): one to four human players on the battle tracks (6 .. 13), a score matrix with negative
and positive entries, the player the winner byte (0x80143F54) names being the player itself, a team-mate or none, and the cases that stop early (a player
without a data link) or point an unset handle at default_car[port]. profile_stats_commit once per processed player (the declared log).
Entry only; the reference records the result (seed_cases.py)."""
import r3_u4_stats as S
import r3_u4_prof as P

TEMPLATE = {'addr': 0x800F497C, 'sym': b'game/render/profile_battle_stats_accumulate.c', 'ret': 'v', 'sp': 0x8081A538}
GRID, WINNER, TEAMS, FLAGS, GSTAT = 0x80149428, 0x80143F54, 0x8012E67C, 0x80150B68, 0x80151578


def seeds(D):
    out = []
    for n in (1, 2, 3, 4):
        for mode in (6, 9, 13):
            for salt in range(4):
                for variant in range(3):
                    handles = [1, 1, 1, 1]
                    loaded = [1, 1, 1, 1]
                    if variant == 1 and n > 1:
                        loaded[n - 1] = 0
                    if variant == 2:
                        handles[0] = 0
                    w = S.scene(n, mode, salt, handles, loaded)
                    sel = mode - 6
                    S.bfill(w, 1548 + 12 * sel, 12, salt, 23)
                    S.fill(w, GSTAT + 12 * sel, 12, salt + 2, 19)
                    for i in range(16):
                        S.put(w, GRID + i, ((i * 7 + salt * 5) % 11) - 4, 1)
                    winner = [0, 1, 3, 2][salt]
                    S.put(w, WINNER, winner, 1)
                    for i in range(4):
                        S.put(w, TEAMS + i, (i + salt) // 2, 1)
                        S.put(w, FLAGS + i, 1 if (i + salt) % 5 == 4 else 0, 1)
                    used = []
                    for i in range(n):
                        if not loaded[i]:
                            break
                        used.append((S.DEFAULT_CAR + 4 * i, mode))
                    out.append({'args': [], 'words': w, 'kids': S.kids(D, used)})
    return out
