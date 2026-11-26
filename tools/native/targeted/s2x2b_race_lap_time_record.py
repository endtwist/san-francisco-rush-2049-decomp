"""Seeds for race_lap_time_record (0x800D2054): the original port calls it directly (race_passed_checkpoint when a car completes a lap), so no session
records a call. Per reference image of a race-type session (s2x2b_lib): car slots 0 and 1 (a human slot and, with one player, a drone: the function
records human slots only), completing a lap at the race clock of the image."""
import s2x2b_lib as L

TEMPLATE = {'addr': 0x800D2054, 'sym': b'race_lap_time_record', 'ret': 'v', 'sp': 0x8081A000}
IMAGES = L.images()
RACE_CLOCK = 0x801543CC


def seeds(D):
    out = []
    for f in L.selected(IMAGES):
        w = L.words(f)
        for s in (0, 1):
            out.append({'args': [s, ('f', L.word(w, RACE_CLOCK))], 'words': w, 'kids': []})
    return out
