"""Seeds for target_overlap_none (0x8010C7CC), the shape test of ObjectModel kind 3, which no recorded session reaches (no object of kind 3 is
placed on the recorded tracks). It ignores its four arguments and returns 0: cases with the argument forms of both shape-test call sites
(race_car_object_hit_test: 0, 0, 0, 0; the table form: object, player slot, position, flag) and words of the game state around the shape
table held at distinct values (no word may change). Entry only; the reference records the result (seed_cases.py)."""

TEMPLATE = {'addr': 0x8010C7CC, 'sym': b'game/objects/target_overlap_none.c', 'ret': 'i', 'sp': 0x8081A000}


def seeds(D):
    guard = {0x80117524 + 4 * i: (0x11111111 * (i + 3)) & 0xFFFFFFFF for i in range(-2, 3)}
    out = [{'args': [0, 0, 0, 0], 'words': dict(guard)}]
    for a in ([0x80152818, 0x8081A010, 0x80152820, 0], [0x8015F000, 0x8081A010, 0x80160000, 1], [0xFFFFFFFF, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF]):
        out.append({'args': a, 'words': dict(guard)})
    return out
