"""Seeds for skid_segment_update (0x800AFB38) and car_skids_update (0x800AFD5C): no session starts a skid mark. skid_segment_update: the pool has a free
node (obj_pool_alloc returns it) or none (the active list is walked, the object farthest from the camera is freed, removed and taken: poly_record_free,
pool_node_remove, obj_pool_alloc), the display-list primitive is allocated (prim_alloc returns a handle) or not (the node goes back), several wheels,
cars and colour tables. The callee log is the registry calls the reference port makes in order; skid_quad_init's vector_copy_scale is a direct callee
(dc-direct) and runs for real. car_skids_update (entry `seeds_cars`): more than two human players, each tyre on / off the road, marking / not marking,
the segment growing past a unit, the terrain colour choice. Entry only: the reference records the result (seed_cases.py).

    seed_cases.py ... --fn 0x800AFB38 --spec skid_segment_update.py                      (entry seeds)
    seed_cases.py ... --fn 0x800AFD5C --spec skid_segment_update.py --entry seeds_cars
"""
import os
import random
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import lib

TEMPLATES = {'seeds': {'addr': 0x800AFB38, 'sym': b'skid_segment_update', 'ret': 'v'},
             'seeds_cars': {'addr': 0x800AFD5C, 'sym': b'car_skids_update', 'ret': 'v'}}
TEMPLATE = {'addr': 0x800AFB38, 'sym': b'skid_segment_update', 'ret': 'v'}
POOL = 0x80155220
NODES = 0x80155B30          # effect_objs, 36 bytes
MARKS = 0x80155290          # skid_marks, 92 bytes
GAME_CAR = 0x80152818
CARS = lib.CARS
VIEW_POS = 0x80150B70 + 36
GSTATE = 0x801174B4
U16_8 = 0x80161378
TIMER = 0x8002EB90
ROAD_LIFT = 0x80123C08
COLOR_A = 0x8011AD8C
COLOR_B = 0x80117438
OBJ_POOL_ALLOC, POOL_NODE_REMOVE, POLY_SET, POLY_FREE, PRIM_ALLOC = 0x8008E3C0, 0x800AFA84, 0x8008C074, 0x8008D0C0, 0x800A78BC
MIDPOINT = 0x800AF844


def node(j):
    return NODES + 36 * j


def common_words(w, rng, slot, color_addr):
    for k in range(12):
        lib.putf(w, GAME_CAR + slot * 952 + 116 + 4 * k, rng.uniform(-30, 30))
    for k in range(4):
        lib.putf(w, CARS + slot * 2056 + 1884 + 4 * k, rng.uniform(-1, 1))
    lib.putf(w, ROAD_LIFT, 0.05)
    lib.putf(w, TIMER, rng.uniform(0, 100))
    for k in range(3):
        lib.putf(w, VIEW_POS + 4 * k, rng.uniform(-50, 50))
        lib.put(w, color_addr + k, rng.randint(0, 255), 1)


def alloc_kids(D, w, rng, mark, color_addr, free_node, pool_full, prim_ok):
    """the callee log of skid_mark_alloc + the rest; returns the kids"""
    kids = []
    chain = [rng.randint(0, 40) for _ in range(rng.randint(2, 4))]
    chain = list(dict.fromkeys(chain))
    if len(chain) < 2:
        chain = [3, 7]
    if GSTATE not in w:                 # one value per case: the tyres of a car share it
        lib.put(w, GSTATE, 0x100 if rng.random() < 0.5 else 0)
        lib.put(w, U16_8, rng.randint(1, 60000), 2)
    flags = w[GSTATE]
    prim_flags = ((1 if flags & 256 else 15) | 4608)
    if pool_full:
        # the active list: chain[0] -> chain[1] -> ... (the last node's next is 0, the loop stops at the node whose next is 0)
        lib.put(w, POOL + 16, node(chain[0]))
        far, fard = chain[0], -1.0
        for idx, j in enumerate(chain):
            lib.put(w, node(j), node(chain[idx + 1]) if idx + 1 < len(chain) else 0)
            for k in range(3):
                lib.putf(w, node(j) + 16 + 4 * k, rng.uniform(-100, 100))
            lib.put(w, node(j) + 12, rng.randint(1, 500))
        kids.append(D.kid(OBJ_POOL_ALLOC, [POOL], 0))
        # the farthest of the nodes the loop visits (all but the last: the loop ends at the node whose next is 0)
        import struct
        def rd(a):
            return struct.unpack('>f', struct.pack('>I', w[a]))[0]
        vp = [rd(VIEW_POS + 4 * k) for k in range(3)]
        fars = chain[0]
        best = -1.0
        for idx, j in enumerate(chain[:-1]):
            dsq = 0.0
            for k in range(3):
                d = struct.unpack('>f', struct.pack('>f', rd(node(j) + 16 + 4 * k) - vp[k]))[0]
                dsq = struct.unpack('>f', struct.pack('>f', dsq + struct.unpack('>f', struct.pack('>f', d * d))[0]))[0]
            if dsq > best:
                best, fars = dsq, j
        kids.append(D.kid(POLY_FREE, [w[node(fars) + 12]], 0))
        kids.append(D.kid(POOL_NODE_REMOVE, [POOL, node(fars)], 0))
        kids.append(D.kid(OBJ_POOL_ALLOC, [POOL], node(fars)))
        use = fars
    else:
        kids.append(D.kid(OBJ_POOL_ALLOC, [POOL], node(free_node)))
        use = free_node
    handle = rng.randint(1, 300) if prim_ok else 0
    kids.append(D.kid(PRIM_ALLOC, [4, 0x8011AD90, w[U16_8] >> 16, color_addr, prim_flags, 1], handle))
    if not prim_ok:
        kids.append(D.kid(POOL_NODE_REMOVE, [POOL, node(use)], 0))
        return kids, use, 0
    kids.append(D.kid(POLY_SET, [handle, 4, mark + 44, 0, node(use) + 28, 0, 0], 0))
    kids.append(D.kid(POLY_SET, [handle, 4, mark + 44, 0, 0, 0, 0], 0))
    return kids, use, handle


def seeds(D):
    out = []
    n = 0
    for slot in (0, 1):
        for tire in (0, 1, 2, 3):
            for color_addr in (COLOR_A, COLOR_B):
                for pool_full in (0, 1):
                    for prim_ok in (1, 0):
                        n += 1
                        rng = random.Random(n)
                        w = {}
                        mark = MARKS + 368 * slot + 92 * tire
                        common_words(w, rng, slot, color_addr)
                        kids, use, handle = alloc_kids(D, w, rng, mark, color_addr, rng.randint(41, 90), pool_full, prim_ok)
                        out.append({'args': [mark, slot, tire, color_addr], 'words': w, 'kids': kids})
    return out


def seeds_cars(D):
    """car_skids_update: each tyre of one car: off the road (0 idle, 3 a mark ends), on the road (1 starts a mark, 2 extends it: the mark's
    length is 0 so the extension only sets the direction or does nothing); callee logs follow the branches"""
    out = []
    n = 0
    for slot in (0, 1, 2):
        for humans in (1, 2, 3):
            for pattern in range(256):         # per tyre a base-4 digit
                n += 1
                if n % 5:
                    continue
                rng = random.Random(n)
                w = {}
                lib.put(w, 0x8014A108, humans << 16, 4)
                if humans >= 3:
                    out.append({'args': [slot], 'words': w, 'kids': []})
                    continue
                kids = []
                car = CARS + 2056 * slot
                gc = GAME_CAR + 952 * slot
                states = [(pattern // (4 ** t)) % 4 for t in range(4)]
                flags = 0
                lib.put(w, lib.G_POLYS, 0x80465000)
                for t in range(4):
                    lib.put(w, 0x8011743C + 4 * t, 1 << t)
                terr = [rng.choice([0, 1, 3]) for _ in range(4)]
                for t in range(4):
                    lib.put(w, car + 1564 + 2 * t, terr[t], 2)
                    lib.put(w, car + 1440 + 2 * t, 1 + t, 2)
                    lib.put(w, 0x80465000 + 24 * (1 + t) + 2, 0, 2)
                    if states[t] in (1, 2):
                        flags |= 1 << t
                lib.put(w, gc + 232, flags)
                lib.put(w, car + 1732, 0xFFFF, 2)
                common_words(w, rng, slot, COLOR_A)
                for t in range(4):
                    st = states[t]
                    mark = MARKS + 368 * slot + 92 * t
                    color_addr = COLOR_A if terr[t] == 0 else COLOR_B
                    if st in (2, 3):
                        lib.put(w, mark, node(10 + t))      # a mark in progress
                        lib.put(w, node(10 + t) + 12, 100 + t)
                        for k in range(3):
                            lib.putf(w, mark + 4 + 4 * k, rng.uniform(-3, 3))
                            lib.putf(w, mark + 16 + 4 * k, rng.uniform(-3, 3))
                        lib.putf(w, mark + 28, 0.0)
                    if st == 1:
                        k2, use, handle = alloc_kids(D, w, rng, mark, color_addr, 60 + t, 0, 1)
                        kids += k2
                    if st == 2:
                        kids.append(D.kid(POLY_SET, [100 + t, 4, mark + 44, 0, node(10 + t) + 28, 0, 0], 0))
                out.append({'args': [slot], 'words': w, 'kids': kids})
    return out


def seeds_cars_one(D):
    """a debugging subset: the first seeds of each callee-log length 1 and 2"""
    full = seeds_cars(D)
    return [o for o in full if len(o['kids']) == 1][:1]
