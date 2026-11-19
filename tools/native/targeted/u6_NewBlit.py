"""Seeds for NewBlit (0x800B3704): the pool limit `blit_active_count >= 200` taken at exactly 200 (returns 0, takes nothing) and the last
blit (count 199: the pool's 200th pointer). The sessions never fill the pool. Entry only; the reference records the result
(seed_cases.py); the callee log of the 199 seed is declared and checked against what the reference calls."""
COUNT = 0x80149788
POOL = 0x80149450
BLITS = 0x80146210
INIT, ADD, UPDATE = 0x800B362C, 0x800A79F4, 0x80094EC8


def seeds(D):
    out = [{'args': [0x80119900, 7, 9], 'words': {COUNT: 200}, 'kids': []},
           {'args': [0, 0, 0], 'words': {COUNT: 200}, 'kids': []},
           {'args': [0x80119900, 7, 9], 'words': {COUNT: 201}, 'kids': []}]
    for idx in (0, 198, 199):
        obj = BLITS + 64 * idx
        kids = [D.kid(INIT, [obj], 0), D.kid(ADD, [0, 0, 0, 7, 9, 0xFFFFFFFF, 0xFFFFFFFF], 5), D.kid(UPDATE, [obj])]
        out.append({'args': [0x80119900, 7, 9], 'words': {COUNT: idx, POOL + 4 * idx: obj}, 'kids': kids})
    return out
