"""Seeds for race_finish_place (0x800D1CE0): the original port calls it directly (race_passed_checkpoint when a car ends its last lap, race_car_reset), so
no session records a call. Per reference image of a race-type session (s2x2b_lib): the first and the last car slot whose place is not locked yet
(game_car[slot].place_locked == 0: the caller's condition), finishing at the race clock of the image."""
import s2x2b_lib as L

TEMPLATE = {'addr': 0x800D1CE0, 'sym': b'race_finish_place', 'ret': 'v', 'sp': 0x8081A000}
IMAGES = L.images()
NUM_CARS, RACE_CLOCK, GAME_CAR, CAR_DATA_SIZE, PLACE_LOCKED = 0x80152744, 0x801543CC, 0x80152818, 952, 0xEF


def seeds(D):
    out = []
    for f in L.selected(IMAGES):
        w = L.words(f)
        free = [s for s in range(min(L.byte(w, NUM_CARS), 6)) if L.byte(w, GAME_CAR + CAR_DATA_SIZE * s + PLACE_LOCKED) == 0]
        for s in sorted(set(free[:1] + free[-1:])):
            out.append({'args': [s, ('f', L.word(w, RACE_CLOCK))], 'words': w, 'kids': []})
    return out
