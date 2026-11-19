"""Seeds for race_teardown (0x800D5A04): no session calls it. Every branch is targeted: the HUD blit set or not, 0..6 cars (the loop calls
car_sound_reset with each car's slot), an effect-node free list of 0, 1 or 3 nodes (each effect_node_free call pops the head: its answer sets
the list word to the next node), no_hud set or not (the game-state request, or the ghost / track / split-screen / state-change sequence).
Entry only (seed_cases.py); the callee log follows the code's path."""
import r2_b4_lib as L

TEMPLATE = {'addr': 0x800D5A04, 'sym': b'', 'ret': 'v'}
NUMCARS, BLIT, FREELIST, NOHUD, TRACK, NPLAYERS = 0x80152744, 0x801541A4, 0x801391F0, 0x80114650, 0x8014978C, 0x80151AD0
POOL = 0x80138880
SLOTADDR = 0x80142DD8 + 24 * 5
D_ = None


def car(i):
    return 0x8014A250 + 2056 * i


def one(no_hud, ncars, blit, nfree, track=3, slots=None):
    D = D_
    words = {NUMCARS: (ncars & 0xFF) << 24, BLIT: blit, FREELIST: (POOL + 24) if nfree else 0, NOHUD: (no_hud & 0xFF) << 24,
             TRACK: (track & 0xFF) << 24, NPLAYERS: 4 << 16, 0x80142DD8 + 24 * 5: 0x00000100}
    slots = slots or [(i * 2 + 1) for i in range(9)]
    for i in range(9):
        words[car(i) + 1988] = slots[i] & 0xFFFF
    kids = [D.kid(0x800B61FC, [0], 0), D.kid(0x800D58CC, [], 0)]
    if blit:
        kids.append(D.kid(0x800B358C, [blit], 0))
    for i in range(ncars):
        kids.append(D.kid(0x800D5828, [slots[i]], 0))
    kids += [D.kid(0x800D5798, [], 0), D.kid(0x800D5374, [], 0)]
    for n in range(nfree):
        node = POOL + 24 * (1 + n)
        nxt = POOL + 24 * (2 + n) if n + 1 < nfree else 0
        kids.append(D.kid(0x8009079C, [node, 1], 0, [(FREELIST, nxt)]))
    kids += [D.kid(0x800B0580, [], 0), D.kid(0x80007270, [0x80142728, 0, 1], 0), D.kid(0x80091B00, [], SLOTADDR),
             D.kid(0x800075E0, [0x80142728, 0, 0], 0), D.kid(0x800075E0, [0x801427A8, SLOTADDR, 0], 0)]
    if not no_hud:
        kids += [D.kid(0x800D510C, [], 0), D.kid(0x800B912C, [track], 0), D.kid(0x800A6BE4, [1], 0), D.kid(0x800CA3B4, [], 0),
                 D.kid(0x8038F454, [], 0)]
    kids.append(D.kid(0x800B6138, [], 0))
    return {'args': [], 'words': words, 'kids': kids}


def seeds(D):
    global D_
    D_ = D
    L.use_sp(0x800D5A04)
    out = []
    for no_hud in (0, 1):
        for ncars in (0, 1, 4, 6):
            for blit in (0, 0x80700000):
                for nfree in (0, 1, 3):
                    out.append(one(no_hud, ncars, blit, nfree, track=(ncars + nfree) % 7))
    return out
