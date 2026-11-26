"""Seeds for results_kills_table_draw (0x80102980), the battle kills table of the results screen (results_laptimes_draw draws it in game mode 6),
which no recorded session shows. The state is the battle results screen's own: each seed takes the entry words of a recorded
results_standings_battle_draw call of the pt_battle2p session (players, names, fonts, language tables, team table), the two format strings of the
data segment from the battle session's reference image, and a kill matrix the two players can have scored (score_grid[scorer][victim]: kills
of the other player add 1, a self-kill adds -1 on the diagonal; each player's kill count CarData.pl_kills is the row total, as battle_hit_event
and the scoreboard keep them).
Entry only; the reference records the result (seed_cases.py).

Regenerate (the cases derive from the ROM and stay out of git). REF is the reference export that `tools/native/diffcheck --perturb`
makes (<DC_BUILD>/ref-<rev>/game); DC_CASES the recorded sessions (default /tmp/native-merge3/cases); DC_SESSION_IMAGES the session
reference images (default /private/tmp/native-run-model/dumps, model_pointer_check.py --make-images). DC_CASES must hold the pt_battle2p recordings (results_standings_battle_draw 0x80101904); DC_SESSION_IMAGES the battle images.
    DC_CASES=... DC_BUILD=... GC_BUILD_DIR=... RUSH_RESOURCES=Rush2049-Mac/Resources python3 tools/native/targeted/seed_cases.py \
        --cases OUT --ref-tree REF --dc-tree game --tree game --fn results_kills_table_draw --spec tools/native/targeted/s2x2a_results_kills_table_draw.py --build BUILD
writes OUT/targeted/80102980.dcc; diffcheck reads it once OUT/targeted is linked into DC_CASES."""
import s2x2a_lib as L

TEMPLATE = {'addr': 0x80102980, 'sym': b'game/frontend/fe10_ptu.c', 'ret': 'v', 'sp': 0x8081A000}

SCORE_GRID = 0x80149428       # s8 [scorer * 4 + victim]
GAME_CAR = 0x80152818         # CarData, 952 bytes
PL_KILLS = 931
PLAYERS = 0x8014A118          # PlayerRec, 76 bytes: byte 0 the car of the player
FORMATS = (0x8012039C, 0x801203A4)
MATRICES = (
    ((0, 0), (0, 0)),
    ((0, 2), (1, 0)),
    ((-1, 3), (4, 0)),
    ((0, 12), (7, -2)),
)


def seeds(D):
    out = []
    fmt = L.image_words('battle', *FORMATS)
    for base in L.case_states(D, 0x80101904, '*pt_battle2p'):
        for m in MATRICES:
            w = dict(base)
            w.update(fmt)
            for s in range(4):
                for v in range(4):
                    L.setb(w, SCORE_GRID + 4 * s + v, m[s][v] if s < 2 and v < 2 else 0)
            for p in range(2):
                car = L.getb(w, PLAYERS + 76 * p)
                L.setb(w, GAME_CAR + 952 * car + PL_KILLS, sum(m[p]))
            out.append({'args': [], 'words': w})
    return out
