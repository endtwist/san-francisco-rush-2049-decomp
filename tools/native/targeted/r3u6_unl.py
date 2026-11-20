"""Seeds of round 3, task U6 for unl_recompute (0x800F2A28): the thresholds of the unlock tables.

The 22 sessions call it with profiles whose totals sit far from every threshold. A seed states the entry of a call with one local player: the
player's profile chain (players[0].handle -> object -> resource -> profile image), the cheat words clear, and one total placed exactly on a
threshold and one below it: the summed mileage of the tracks (transmissions, engines, tires, frames), the stunt points (the track unlocks of
the stunt cups) and the battle points (the track unlocks of the battle arenas). No coin bits are set, so the 20 bit counts of the call are
zero (the callee log). Entry only: the reference records the result (seed_cases.py).
"""

HANDLE_WORD = 0x8014A160      # players[0].handle
NUM_HUMANS = 0x8014A108       # s16, high half
SLOT = 0x80260000
OBJECT = 0x80260100
RESOURCE = 0x80260200
PROFILE = 0x80260400
BITCOUNT = 0x800B78A4

MILEAGE = (100, 150, 200, 250, 300, 400, 500, 600, 700, 800, 1200, 1600, 2000)
STUNT = (100000, 250000, 500000, 1000000)
BATTLE = (100, 250, 500, 1000)


def entry(D, put):
    prof = bytearray(0x810)
    put(prof)
    words = {NUM_HUMANS: 1 << 16, HANDLE_WORD: SLOT, SLOT: OBJECT, OBJECT + 44: RESOURCE, RESOURCE: PROFILE}
    for off in range(0, 0x810, 4):
        w = int.from_bytes(prof[off:off + 4], 'big')
        if w:
            words[PROFILE + off] = w
    return {'args': [], 'words': words, 'kids': [D.kid(BITCOUNT, [0, 16], 0) for _ in range(20)]}


def set32(prof, off, v):
    prof[off:off + 4] = (v & 0xFFFFFFFF).to_bytes(4, 'big')


def set16(prof, off, v):
    prof[off:off + 2] = (v & 0xFFFF).to_bytes(2, 'big')


def thresholds(D):
    out = []
    for t in MILEAGE:
        for raw in (10 * t, 10 * t - 1, 10 * t + 9):
            out.append(entry(D, lambda p, raw=raw: set32(p, 140 + 88, raw)))
    for t in STUNT:
        for pts in (t, t - 1, t + 1):
            out.append(entry(D, lambda p, pts=pts: set32(p, 1292 + 12, pts)))
    for t in BATTLE:
        for pts in (t, t - 1, t + 1):
            out.append(entry(D, lambda p, pts=pts: set16(p, 1548 + 8, pts)))
    # both totals at once, the tracks and the cups each a quarter of the threshold
    for t in (100000, 500000):
        out.append(entry(D, lambda p, t=t: [set32(p, 1292 + 12 + 64 * k, t // 4) for k in range(4)]))
        out.append(entry(D, lambda p, t=t: [set32(p, 1292 + 12 + 64 * k, t // 4 - (k == 3)) for k in range(4)]))
    for t in (250, 500, 100, 1000):
        out.append(entry(D, lambda p, t=t: [set16(p, 1548 + 8 + 12 * q, t // 8) for q in range(8)]))
        out.append(entry(D, lambda p, t=t: [set16(p, 1548 + 8 + 12 * q, t // 8 - (q == 7)) for q in range(8)]))
    return out
