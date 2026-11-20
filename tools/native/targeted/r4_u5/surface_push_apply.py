"""Seeds for surface_push_apply (0x800E1F80), no session calls it. The push record is a collision polygon (Car.unk_648: flags +2, direction
= the first three body halfwords +4), the wheel loads and surfaces decide the branch: strong flag-0x10 push (magnitude x8 above 50, and
exactly 50 / 56), three or more loaded-free wheels on a surface, fewer (one to two), flag 0x20 (the direction comes from a scene camera),
none. Entry only: the reference records the result (seed_cases.py); the callees (mat3_mul_vec3, vec3_normalize, camera_scene_dir_get) run
for real on both sides.

    seed_cases.py --cases C --ref-tree REF --dc-tree game --fn 0x800E1F80 --spec surface_push_apply.py
"""
import os
import random
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import lib

TEMPLATE = {'addr': 0x800E1F80, 'sym': b'surface_push_apply', 'ret': 'v'}
POLYS = 0x80465000       # the polygon table (24-byte records)
PUSH = 0x80466000        # the push record (a polygon too)


def seeds(D):
    out = []
    n = 0
    for car in (0, 3):
        m = lib.CARS + 2056 * car
        for mag5 in (0, 6, 7, 8, 31):                  # flags bits 11-15; x8 when flag 0x10: 48, 56, 64 ...
            for fl in (0x10, 0x20, 0x30, 0x00, 0x40 | 0x10):
                for nwheels in (0, 1, 2, 3, 4):
                    for load_zero in (0, 1):
                        n += 1
                        rng = lib.random.Random(n)
                        w = {}
                        lib.put(w, m + 1608, PUSH)
                        lib.put(w, PUSH + 0, rng.randint(0, 0xFFFF) << 16 | ((mag5 << 11) | fl))
                        lib.put(w, PUSH + 4, (rng.randint(-16384, 16384) & 0xFFFF) << 16 | (rng.randint(-16384, 16384) & 0xFFFF))
                        lib.put(w, PUSH + 8, (rng.randint(-16384, 16384) & 0xFFFF) << 16)
                        lib.put(w, lib.G_POLYS, POLYS)
                        for i in range(4):
                            lib.putf(w, m + 1516 + 4 * i, 0.0 if (load_zero or i % 2) else lib.rnd_f(rng, 0.1, 3))
                            surf = 1 + i
                            lib.put(w, m + 1440 + 2 * i, surf, 2)
                            lib.put(w, POLYS + 24 * surf, 0, 4)
                            lib.put(w, POLYS + 24 * surf, (0x30 if i < nwheels else 0x00) << 0, 4)
                            lib.put(w, POLYS + 24 * surf + 0, 0, 2)
                            lib.put(w, POLYS + 24 * surf + 2, 0x30 if i < nwheels else (0x10 if i == 3 else 0), 2)
                        for off in (544, 556, 100, 292):
                            for j in range(3 if off != 100 else 12):
                                lib.putf(w, m + off + 4 * j, lib.rnd_f(rng))
                        for j in range(9):
                            lib.putf(w, m + 748 + 4 * j, lib.rnd_f(rng, -1, 1))
                        lib.putf(w, m + 0x5BC, rng.choice([1.0, 80.0, 123.5]))
                        lib.putf(w, m + 1588, lib.rnd_f(rng, 0.5, 2))
                        if fl & 0x20:
                            lib.put(w, lib.CAM_COUNT, 2)
                            for k in range(2):
                                lib.camera(w, k, mag5 if k == 1 else 9, idx=k, mode=rng.choice([0, 8]), f10=lib.rnd_f(rng, -2, 2), rng=rng)
                        out.append({'args': [m], 'words': w, 'kids': []})
    return out
