"""Seeds for car_anim_slot_init (0x800B08FC): no session calls it through the registry (car_scene_slots_init holds a private copy). Game modes
2, 6 and others, the car's s7CA halfword zero and not, slots 0 to 3, animation slot 0 and 1, several car types (so the texframes entry and
the parameter table byte differ). The callee log is the two registry calls it makes: scene_node_create_owned (texture id, 15, the owner
handle of the trail slot, 0, slot, -1, 1) returning the new handle, and scene_node_hide (handle, 1, 15). The new node's transform is the
car record's own position words (a mapped member), so the write of the height shows. Entry only: the reference records the result
(seed_cases.py).

    seed_cases.py --cases C --ref-tree REF --dc-tree game --fn 0x800B08FC --spec car_anim_slot_init.py
"""
import os
import random
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import lib

TEMPLATE = {'addr': 0x800B08FC, 'sym': b'car_anim_slot_init', 'ret': 'v'}
GAME_MODE = 0x8014A110
PARAM = 0x8011128C       # car_param_idx
TEXFRAMES = 0x801427C0
CARDATA = 0x80152818
MODELS = 0x8012E700
CREATE = 0x800AF5E0
HIDE = 0x8008AE8C
HEIGHT = 0x80123C1C


def seeds(D):
    out = []
    n = 0
    for mode in (0, 1, 2, 6, 3):
        for s7ca in (0, 5):
            for slot in (0, 2, 3):
                for idx in (0, 1):
                    for ctype in (0, 4, 12):
                        n += 1
                        rng = random.Random(n)
                        w = {}
                        m = lib.CARS + 2056 * slot
                        lib.put(w, GAME_MODE, mode)
                        lib.put(w, m + 1994, s7ca, 2)
                        lib.put(w, m + 8, ctype, 1)
                        param = rng.randint(0, 5)
                        lib.put(w, PARAM + 13 + slot * 13 + ctype, param, 1)
                        k = param * 4 + idx + 226
                        tex = rng.randint(1, 0x7FFF)
                        lib.put(w, TEXFRAMES + 2 * k, tex, 2)
                        owner = rng.randint(1, 40)
                        lib.put(w, CARDATA + slot * 952 + 656 + idx * 24 + 6, owner, 2)
                        hd = rng.randint(1, 50)
                        lib.put(w, HEIGHT, lib.bits(rng.uniform(-3, 3)))
                        lib.put(w, MODELS + hd * 68 + 8, lib.CARS + 0x40 - 40)      # the object record: +40 is the car's position y
                        kids = []
                        if not (mode in (2, 6) or s7ca != 0):
                            kids = [D.kid(CREATE, [tex, 15, owner, 0, slot, -1, 1], hd),
                                    D.kid(HIDE, [hd, 1, 15], 0)]
                        out.append({'args': [slot, idx], 'words': w, 'kids': kids})
    return out
