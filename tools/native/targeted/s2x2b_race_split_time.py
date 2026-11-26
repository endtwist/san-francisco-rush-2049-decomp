"""Seeds for race_split_time (0x800D2458): the original port calls it directly (race_passed_checkpoint, for a local human crossing the finish
checkpoint), so no session records a call. Per reference image of a race-type session (s2x2b_lib): every human slot (0 .. num_humans - 1) at the race
clock of the image."""
import s2x2b_lib as L

TEMPLATE = {'addr': 0x800D2458, 'sym': b'race_split_time', 'ret': 'v', 'sp': 0x8081A000}
IMAGES = L.images()
RACE_CLOCK, NUM_HUMANS = 0x801543CC, 0x8014A108


def seeds(D):
    out = []
    for f in L.selected(IMAGES):
        w = L.words(f)
        for s in range(max(1, min(L.shalf(w, NUM_HUMANS), 4))):
            out.append({'args': [s, ('f', L.word(w, RACE_CLOCK))], 'words': w, 'kids': []})
    return out
