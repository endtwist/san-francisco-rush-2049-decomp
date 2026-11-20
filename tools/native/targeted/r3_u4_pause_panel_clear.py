"""Seeds for pause_panel_clear (0x800B4E68): the panel kinds 0 .. 9 (0 removes the first blit and syncs the options of the human players whose profile is
loaded, 1 .. 8 only remove the shared and the kind 6, 8 and 7 blits, 9 does nothing but release the boxes), the number of human players 0 .. 4 (a player after
the last human is never synced), each of the five blit words set or clear, profiles loaded for some of the players. The calls are RemoveBlit, profile_options_sync
and ui_boxes_release_all (registry calls: the declared log). Entry only; the reference records the result (seed_cases.py)."""
import r3_u4_stats as S

TEMPLATE = {'addr': 0x800B4E68, 'sym': b'game/frontend/pause_panel_clear.c', 'ret': 'v', 'sp': 0x8081A538}
KIND, BLITS, BOX = 0x801170FC, (0x80117338, 0x8011733C, 0x80117340, 0x80117344, 0x80117348), 0x8011734C
REMOVE, SYNC, RELEASE = 0x800B358C, 0x800B4DA4, 0x800B45BC


def seeds(D):
    out = []
    k = 0
    for kind in range(10):
        for nh in range(5):
            for mask in (0, 31, 1, 2, 4, 8, 16, 21):
                k += 1
                loaded = [1 if (i + k) % 3 else 0 for i in range(4)]
                w = S.scene(nh, 0, k, (1, 1, 1, 1), loaded)
                S.put(w, KIND, kind, 4)
                kids = []
                for b in range(5):
                    if mask >> b & 1:
                        S.put(w, BLITS[b], 0x8013C0A0 + 0x40 * b, 4)
                S.put(w, BOX, 0x8013D000, 4)
                if kind == 0:
                    if mask & 1:
                        kids.append(D.kid(REMOVE, [0x8013C0A0]))
                    for i in range(nh):
                        if loaded[i]:
                            kids.append(D.kid(SYNC, [S.DEFAULT_CAR + 4 * i]))
                if 0 <= kind <= 8:
                    for b in (1, 2, 3, 4):
                        if mask >> b & 1:
                            kids.append(D.kid(REMOVE, [0x8013C0A0 + 0x40 * b]))
                kids.append(D.kid(RELEASE, [0]))
                out.append({'args': [], 'words': w, 'kids': kids})
    return out
