"""Seeds for anim_object_start (0x800C1604), the branch the sessions take rarely: a scene that is not a collision scene (game mode other than 2 or
scene id 0), the key table with a key just past the scene's key count (the loop bounds), different key time maxima (the control record's f14), scene
flags 32 (the camera list), 64 / 16384 / 32768 (the model colour table), the object model shapes 361 and 365 (the camera slot value and the node's
timer), and the free effect node present or not. No key has flag bit 1, so the path reset (whose callee log the seeds would have to repeat) is
not reached; the rows that do reach it are the recorded cases. Entry only: the reference records the result (seed_cases.py).

    seed_cases.py --cases C --ref-tree REF --dc-tree game --fn 0x800C1604 --spec anim_object_start.py
"""
import os
import random
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import lib

TEMPLATE = {'addr': 0x800C1604, 'sym': b'anim_object_start', 'ret': 'v'}
GAME_MODE = 0x8014A110
MODELS = 0x80117530
FREELIST = 0x801391F0
NODES = 0x80138880
MODEL_TAB = 0x8012E700
ALLOC = 0x80090284
COLOUR = 0x80142A78


def seeds(D):
    out = []
    n = 0
    for shape in (0, 361, 365):
        for sflags in (0, 32, 64, 64 | 16384, 64 | 32768, 32 | 64):
            for mode in (0, 2, 6):
                for count in (1, 3):
                    for node_ok in (1, 0):
                        n += 1
                        rng = random.Random(n)
                        w = {}
                        o = lib.OBJ
                        c = lib.CTL
                        s = lib.SCN
                        ks = lib.KEYS
                        tbl = rng.randint(1, 120)
                        slot = rng.randint(0, 40)
                        lib.put(w, GAME_MODE, mode)
                        lib.put(w, o + 4, 0, 1)                       # flags: bit 0 clear
                        lib.put(w, o + 14, slot, 2)
                        lib.put(w, o + 16, tbl, 2)
                        lib.put(w, o + 108, c)
                        lib.put(w, c + 0, s)
                        lib.put(w, s + 16, sflags)
                        sid = 5 if mode != 2 or rng.random() < 0.5 else 0      # mode 2 with id 0 takes the same branch
                        lib.put(w, s + 20, (count << 16) | (sid & 0xFFFF))
                        lib.put(w, s + 28, ks)
                        # keys 0 .. count (one past the count): time maxima, the one past the count the largest
                        for i in range(count + 1):
                            lib.putf(w, ks + 68 * i + 60, (rng.uniform(0, 5) if i < count else 50.0))
                            lib.put(w, ks + 68 * i + 64, 0)
                        lib.put(w, MODELS + 48 * tbl + 12, rng.randint(1, 0xFFFFFF))
                        lib.put(w, MODELS + 48 * tbl + 20, shape & 0xFFFF, 2)
                        lib.put(w, lib.CAM_COUNT, rng.randint(0, 3))
                        lib.put(w, MODEL_TAB + 68 * slot + 0x14, 0, 2)
                        lib.put(w, COLOUR + 2, rng.randint(1, 60000), 2)
                        kids = []
                        if not (mode == 2 and sid > 0):
                            node = NODES + 24 * rng.randint(0, 40)
                            lib.put(w, FREELIST, rng.choice([0, NODES + 24 * 50]))
                            kids = [D.kid(ALLOC, [], node if node_ok else 0)]
                        out.append({'args': [o], 'words': w, 'kids': kids})
    return out
