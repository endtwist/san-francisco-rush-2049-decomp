"""Seeds for race_frame_players (0x800EC0DC): the original port calls it directly (race_frame_update), so no session records a call. One seed per
reference image of a race-type session in the pre-GO, racing, finished or attract state (the first image of each state: every callee runs for
real and a seed takes minutes): the game state of that image (s2x2b_lib)."""
import s2x2b_lib as L

TEMPLATE = {'addr': 0x800EC0DC, 'sym': b'race_frame_players', 'ret': 'v', 'sp': 0x8081A000}
IMAGES = L.images(first_per_state=True)


def seeds(D):
    return [{'args': [], 'words': L.words(f), 'kids': []} for f in L.selected(IMAGES)]
