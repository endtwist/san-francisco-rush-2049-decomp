"""Seeds for race_rank_update (0x800D1AB0): the original port calls it directly (race_distance_update, race_finish_place), so no session records a call. One seed per
reference image of a race-type session in the pre-GO, racing, finished or attract state: the game state of that image (s2x2b_lib)."""
import s2x2b_lib as L

TEMPLATE = {'addr': 0x800D1AB0, 'sym': b'race_rank_update', 'ret': 'v', 'sp': 0x8081A000}
IMAGES = L.images()


def seeds(D):
    return [{'args': [], 'words': L.words(f), 'kids': []} for f in L.selected(IMAGES)]
