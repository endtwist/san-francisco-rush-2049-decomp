"""Seeds for race_frame_update (0x800FA9B4): the original port calls it directly (the frame loop), so no session records a call. One seed per
reference image of a race-type session in the pre-GO, racing, finished or attract state (the first image of each state: every callee runs for
real and a seed takes minutes): the game state of that image (s2x2b_lib).
The sessions cover the modes of its switch (race, stunt 4, obstacle 5, battle 6)."""
import s2x2b_lib as L

TEMPLATE = {'addr': 0x800FA9B4, 'sym': b'race_frame_update', 'ret': 'v', 'sp': 0x8081A000}
IMAGES = L.images(first_per_state=True)


def seeds(D):
    return [{'args': [], 'words': L.words(f), 'kids': []} for f in L.selected(IMAGES)]
