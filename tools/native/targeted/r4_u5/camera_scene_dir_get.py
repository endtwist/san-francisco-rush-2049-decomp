"""Seeds for camera_scene_dir_get (0x800C1A00), no session calls it: a list of 0 to 4 scene cameras, a scene id that matches the first, a later or
no camera, mode bit 8 set and clear (the sign of the direction), key index 0 to 2, ids sharing a value (the first match wins). Entry only: the
reference records the result (seed_cases.py).

    seed_cases.py --cases C --ref-tree REF --dc-tree game --fn 0x800C1A00 --spec camera_scene_dir_get.py
"""
import os
import random
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import lib

TEMPLATE = {'addr': 0x800C1A00, 'sym': b'camera_scene_dir_get', 'ret': 'v'}
OUT = 0x80152818 + 0xA4      # three consecutive f32 members of a car record (game_car[0].V_A4): mapped, so the written result shows


def seeds(D):
    out = []
    n = 0
    for count in (0, 1, 2, 4):
        for want in (0, 1, 2, 3, 99):
            for mode in (0, 8, 0x108):
                for idx in (0, 1, 2):
                    n += 1
                    rng = random.Random(n)
                    w = {}
                    lib.put(w, lib.CAM_COUNT, count)
                    ids = [10 + (k if k != 2 else 0) for k in range(count)]      # camera 2 shares the id of camera 0
                    for k in range(count):
                        lib.camera(w, k, ids[k], idx=idx, mode=mode, f10=lib.rnd_f(rng, -2, 2), rng=rng)
                    query = 99 if want == 99 else 10 + min(want, 3) if want < 3 else 13
                    out.append({'args': [query, OUT], 'words': w, 'kids': []})
    return out
