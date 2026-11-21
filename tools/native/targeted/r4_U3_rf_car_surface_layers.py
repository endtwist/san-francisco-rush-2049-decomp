"""Seeds for rf_car_surface_layers (0x800DFBA0): the 22 sessions keep the car on one surface at a few speeds, so most of the layer choice is never taken.
Stated here: the four wheel surfaces (0 to 3, and an unknown one) in many combinations, the speed halfword over its range, the per-wheel levels that
floor surface 1, and the three layer states (voice handle -1 or set), so that each of the three outcomes (layer B wins, layer C wins, neither) is made with and
without a layer to start, the second sound at the C threshold (the constant 0x80124374 below, at and above the sum), and the ties of the sums. Entry only: the car
(model record of slot s), the layer records of the slot, the two constants; the callee log is declared by a Python mirror of the C (`trace`, f32 steps rounded
after every operation); the reference records the result and a seed whose declared log differs from what the reference calls is dropped.
"""
import itertools
import r2_b4_lib as L
import dcc_lib as D

TEMPLATE = {'addr': 0x800DFBA0, 'sym': b'rf_car_surface_layers', 'ret': 'v'}
CARS = 0x8014A250
STRIDE = 0x808
LAYERS = 0x801406C0
K0, K1 = 0x80124370, 0x80124374
SND_FREE, INIT, SND_PLAY, UPDATE = 0x80091C04, 0x800D54BC, 0x80092360, 0x800DFB08
f32 = L.f32
fb = L.fb


def nth(n):
    return 2.0 if n == 1 else 4.0 if n == 2 else 8.0


def surf_x(mph, div, zero_skip):
    x = f32(float(mph >> 2) / div)
    if zero_skip and x == 0.0:
        return x
    if x < 0.0:
        x = -x
    if x < 0.0:
        x = 0.0
    elif 1.0 < x:
        x = 1.0
    o = f32(1.0 - x)
    return f32(1.0 - f32(o * o))


def kid(addr, args, ret=0):
    k = L.kid_args(D, addr, args)
    k['ret'] = (ret & 0xFFFFFFFF, 0, 0, 0)
    return k


def trace(slot, surf, mph, lvl, handles, k0, k1):
    """the callee log of the function for the parameters: [kids], (A, B, C)"""
    l = LAYERS + 0x3C * slot
    na = nb = nc = 0
    A = B = C = 0.0
    for w in range(4):
        s = surf[w]
        if s == 0:
            x = surf_x(mph, 160.0, 0)
            na += 1
            A = f32(A + f32(x / nth(na)))
        elif s == 1:
            nb += 1
            x = surf_x(mph, 80.0, 1)
            if x < lvl[w]:
                x = lvl[w]
            B = f32(B + f32(x / nth(nb)))
        elif s in (2, 3):
            nc += 1
            x = surf_x(mph, 80.0, 1)
            C = f32(C + f32(x / nth(nc)))
    kids = []

    def stop(k):
        kids.append(kid(SND_FREE, [('i', handles[k])]))
        kids.append(kid(INIT, [('i', l + 0x14 * k)]))

    if A < B and C < B:
        if handles[0] == -1:
            stop(1)
            stop(2)
            kids.append(kid(SND_PLAY, [('i', 0xB), ('i', slot), ('i', 1), ('i', 2)], 301))
        st = B if 0.5 < B else 0.5
        lv = f32(B * k0)
        kids.append(kid(UPDATE, [('i', l), ('f', lv), ('f', f32(st - 0.25))]))
    elif A < C and B < C:
        if handles[1] == -1:
            stop(0)
            stop(2)
            if k1 < C:
                kids.append(kid(SND_PLAY, [('i', 0x15), ('i', slot), ('i', 2), ('i', 1)], 302))
            kids.append(kid(SND_PLAY, [('i', 0x14), ('i', slot), ('i', 1), ('i', 2)], 303))
        kids.append(kid(UPDATE, [('i', l + 0x14), ('f', C), ('f', 1.0)]))
    elif handles[2] == -1:
        stop(0)
        stop(1)
    return kids, (A, B, C)


def make(slot, surf, mph, lvl, handles, k0, k1):
    car = CARS + slot * STRIDE
    l = LAYERS + 0x3C * slot
    words = {car + 0x7C4: slot & 0xFFFF,
             car + 0x61C: (surf[0] << 16) | surf[1], car + 0x620: (surf[2] << 16) | surf[3],
             car + 0x758: (mph & 0xFFFF) << 16,
             K0: fb(k0), K1: fb(k1)}
    for w in range(4):
        words[car + 0x7F8 + 4 * w] = fb(lvl[w])
    for k in range(3):
        words[l + 0x14 * k] = handles[k] & 0xFFFFFFFF
    kids, sums = trace(slot, surf, mph, lvl, handles, k0, k1)
    return {'args': [car], 'words': words, 'kids': kids}, sums


def seeds(D):
    out = []
    surfaces = [(0, 0, 0, 0), (1, 1, 1, 1), (2, 2, 2, 2), (3, 3, 3, 3), (0, 1, 2, 3), (1, 0, 0, 1), (2, 3, 1, 0), (0, 0, 1, 1), (3, 2, 2, 0), (1, 1, 2, 2),
                (0, 5, 1, 7), (4, 4, 4, 4)]
    speeds = (0, 4, 40, 200, -120, 1000, 32767)
    handle_sets = ((-1, -1, -1), (5, -1, -1), (-1, 6, -1), (-1, -1, 7), (5, 6, 7))
    levels = ((0.0, 0.0, 0.0, 0.0), (0.5, 0.25, 0.75, 1.0))
    for slot in (0, 2):
        for surf, mph, hs, lvl in itertools.product(surfaces, speeds, handle_sets, levels):
            if (hash((surf, mph, hs, lvl)) % 9) != 0:     # a third of the product is enough to reach every outcome
                continue
            sd, _ = make(slot, surf, mph, lvl, hs, 0.8, 0.3)
            out.append(sd)
    # the second sound at the C threshold: the constant equal to the sum, just below and just above it
    for surf in ((2, 2, 2, 2), (3, 2, 0, 0), (2, 3, 3, 1)):
        for mph in (40, 200, 4000):
            _, (A, B, C) = make(0, surf, mph, (0.0,) * 4, (-1, -1, -1), 0.8, 0.3)
            for k1 in (C, f32(C * 0.999), f32(C * 1.001), 0.0):
                sd, _ = make(0, surf, mph, (0.0,) * 4, (-1, -1, -1), 0.8, k1)
                out.append(sd)
    return out
