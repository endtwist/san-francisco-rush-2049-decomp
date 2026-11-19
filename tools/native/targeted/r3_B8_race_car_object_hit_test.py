"""Seeds for race_car_object_hit_test (0x800BEAA0): the paths the 22 sessions leave out or reach only a few times. Entry only (made up from the C, no
ROM data): the game state and mode words, the battle object pool (a chain of 8-byte nodes naming level objects), the object type table (shape = kind,
onHit = callback), the shape-test table, the car's position, the object tree (28-byte nodes, bounds in x and z, the child indices the leaf search
follows), the key array of a leaf and the level objects (112 bytes: flags +4, type +16, position +68, size +84, player +92). A mirror of the control
flow (`trace`) states the callee log: the shape tests (answered 0 or 1), the onHit handlers and the pool_node_remove calls. The reference port records
the result (seed_cases.py); a mirror error shows as fewer seeds recorded. Trees whose leaf search does not end are not seeded.
"""
import glob
import os
import random
import struct
import r2_b4_lib as L
import dcc_lib as D

TEMPLATE = {'addr': 0x800BEAA0, 'sym': b'race_car_object_hit_test', 'ret': 'v'}
ADDR = 0x800BEAA0
GSTATE = 0x801174B4
UNK6994 = 0x80156994
GAME_MODE = 0x8014A110
GAME_CAR = 0x80152818
LEVEL = 0x80149770         # object_tree +0, placement_keys +0x50
POOL = 0x80151AA8          # active +16
SHAPES = 0x80117518
TYPES = 0x80117530         # 48 bytes: callback +8, kind (s16) +16
TREE = 0x803C2000        # inside a block the model maps word for word (unk_803C02F0)
KEYS = 0x803C3000
NODES = 0x803C4000
OBJS = 0x8014D750
POOL_NODE_REMOVE = 0x800AFA84
SHAPE_FN = (0x8010C6C8, 0x8010C448, 0x8010C588, 0x8010C7CC, 0x8010C02C, 0x8010C2E4)
HANDLERS = (0, 0x8010DF90, 0x8010E72C, 0x8010D9CC)
OBJ_SIZE = 112


def sp():
    for f in sorted(glob.glob(os.path.join(os.environ.get('DC_CASES', ''), '*', '%08X.dcc' % ADDR))):
        if '/perturbed/' in f or '/targeted/' in f:
            continue
        r = D.read(f)
        if r:
            return r[0]['sp']
    return 0x8081A000


def fb(x):
    return L.fb(x)


def f32(x):
    return L.f32(x)


def kid(addr, args, ret=0):
    k = L.kid_args(D, addr, [('i', a) for a in args])
    k['ret'] = (ret & 0xFFFFFFFF, 0, 0, 0)
    return k


class Case:
    def __init__(self, rnd):
        self.rnd = rnd
        self.w = {}
        self.kids = []

    def put(self, a, v):
        self.w[a] = v & 0xFFFFFFFF


def build(rnd, special=None):
    c = Case(rnd)
    player = rnd.randrange(6)
    mode = rnd.choice([6, 6, 1, 0])
    gstate = rnd.choice([0, 8, 0x108])
    unk6994 = rnd.choice([0, 1])
    c.put(GSTATE, gstate)
    c.put(UNK6994 & ~3, (unk6994 & 0xFF) << 24 if (UNK6994 & 3) == 0 else unk6994)
    c.put(GAME_MODE, mode)
    fp = (sp() - 80) & ~7
    # type table: 8 types, kind 0..5 (valid) and 7 / -1 (the leaf walk skips them), handlers
    ntypes = 8
    kinds = [rnd.randrange(6) for _ in range(ntypes)]
    kinds[rnd.randrange(ntypes)] = rnd.choice([7, -1, 6])
    cbs = [rnd.choice(HANDLERS) for _ in range(ntypes)]
    for t in range(ntypes):
        c.put(TYPES + 48 * t + 8, cbs[t])
        c.put(TYPES + 48 * t + 16, (kinds[t] & 0xFFFF) << 16)
    for i, fn in enumerate(SHAPE_FN):
        c.put(SHAPES + 4 * i, fn)
    # level objects
    nobj = 6
    objs = []
    for j in range(nobj):
        o = OBJS + OBJ_SIZE * j
        typ = rnd.randrange(ntypes)
        flags = rnd.choice([0x0A, 0x0A, 0x02, 0x08, 0x0E, 0x00, 0x1A])
        px, py, pz, rad = [rnd.choice([-4.0, 0.5, 3.0, 10.0]) for _ in range(4)]
        slot = rnd.choice([0, 0x7F, -1])
        c.put(o + 4, (flags & 0xFF) << 24)
        c.put(o + 16, typ << 16)
        c.put(o + 68, fb(px)); c.put(o + 72, fb(py)); c.put(o + 76, fb(pz)); c.put(o + 84, fb(rad))
        c.put(o + 92, (slot & 0xFF) << 24)
        objs.append({'addr': o, 'type': typ, 'flags': flags, 'slot': slot})
    # the pool: a chain of up to 4 nodes (active = the last, linked back through +0), each naming an object whose kind is valid
    valid = [j for j in range(nobj) if kinds[objs[j]['type']] in range(6)]
    chain = []
    if valid:
        for k in range(rnd.randrange(0, 5)):
            chain.append((NODES + 8 * k, objs[rnd.choice(valid)]))
    prev = 0
    for addr, o in chain:
        c.put(addr, prev)
        c.put(addr + 4, o['addr'])
        prev = addr
    c.put(POOL + 16, prev)
    # the car's position and the tree
    pos = [rnd.choice([-5.0, 0.0, 1.5, 7.0, 20.0]) for _ in range(3)]
    if special:
        pos = [1.5, 0.0, 7.0]
    gc = GAME_CAR + 952 * player
    for i in range(3):
        c.put(gc + 8 + 4 * i, fb(pos[i]))
    c.put(LEVEL, TREE)
    c.put(LEVEL + 0x50, KEYS)
    nn = 6
    nodes = []
    for n in range(nn):
        minx, minz = rnd.choice([-10.0, -5.0, 0.0]), rnd.choice([-10.0, -5.0, 0.0])
        maxx, maxz = rnd.choice([5.0, 10.0, 30.0]), rnd.choice([5.0, 10.0, 30.0])
        flags = rnd.choice([0, 1, 1])
        cnt, first, c2, c3 = rnd.randrange(nn), rnd.randrange(0, 4), rnd.randrange(nn), rnd.randrange(nn)
        if special:
            # the root is internal; its child (node 1) has the car's coordinate as its far bound (equal or not), the leaves differ in their key ranges
            minx, minz, maxx, maxz = -10.0, -10.0, 30.0, 30.0
            flags, cnt, first, c2, c3 = 0, 2, 3 * (n - 2) if n >= 2 else 0, 0, 0
            if n == 0:
                flags, cnt, first, c2, c3 = 1, 2, 3, 1, 4
            if n == 1:
                maxx = {'a': 1.5, 'b': 1.5, 'c': 3.0, 'd': 1.5}[special]
                maxz = {'a': 7.0, 'b': 20.0, 'c': 7.0, 'd': 5.0}[special]
        a = TREE + 28 * n
        c.put(a, flags)
        c.put(a + 4, fb(minx)); c.put(a + 8, fb(maxx)); c.put(a + 12, fb(minz)); c.put(a + 16, fb(maxz))
        c.put(a + 20, (cnt << 16) | first)
        c.put(a + 24, (c2 << 16) | c3)
        nodes.append({'flags': flags, 'minx': minx, 'maxx': maxx, 'minz': minz, 'maxz': maxz, 'count': cnt, 'first': first, 'c2': c2, 'c3': c3})
    # keys
    keys = []
    for k in range(10):
        key = 0 if rnd.randrange(5) == 0 else objs[rnd.randrange(nobj)]['addr']
        keys.append(key)
        c.put(KEYS + 4 * k, key)
    # the mirror
    kids = []
    byaddr = {o['addr']: o for o in objs}
    shape_ret = lambda: rnd.choice([0, 1])
    if (gstate & 8) and unk6994 == 0:
        return {'args': [player], 'words': c.w, 'kids': kids}
    if mode == 6:
        for addr, o in reversed(chain):
            kind = kinds[o['type']]
            r = shape_ret()
            kids.append(kid(SHAPE_FN[kind] if False else c.w[SHAPES + 4 * kind], [fp, o['addr'] + 68, o['addr'] + 84, 0], r))
            if r:
                o['flags'] |= 4
                if cbs[o['type']]:
                    kids.append(kid(cbs[o['type']], [o['addr']]))
                kids.append(kid(POOL_NODE_REMOVE, [POOL, addr]))
    p = [f32(x) for x in pos]
    idx = 0
    steps = 0
    while True:
        steps += 1
        if steps > 40:
            return None
        n = nodes[idx] if idx < nn else None
        if n is None:
            return None            # the walk left the stated table
        if f32(n['minx']) <= p[0] < f32(n['maxx']) and f32(n['minz']) <= p[2] < f32(n['maxz']):
            if n['flags'] & 1:
                ch = nodes[n['c2']]
                z, x = f32(ch['maxz']), f32(ch['maxx'])
                if z <= p[2]:
                    idx = n['count'] if p[0] < x else n['first']
                else:
                    idx = n['c2'] if p[0] < x else n['c3']
            else:
                leaf = n
                break
        else:
            return {'args': [player], 'words': c.w, 'kids': kids}
    for i in range(leaf['count']):
        key = keys[leaf['first'] + i] if leaf['first'] + i < len(keys) else None
        if key is None:
            return None
        if key == 0:
            continue
        o = byaddr[key]
        if not (o['flags'] & 2 and o['flags'] & 8):
            continue
        kind = kinds[o['type']]
        if kind < 0 or kind > 5:
            continue
        r = shape_ret()
        if kind <= 2:
            kids.append(kid(c.w[SHAPES + 4 * kind], [fp, o['addr'] + 68, o['addr'] + 84, 0], r))
        else:
            kids.append(kid(c.w[SHAPES + 4 * kind], [o['addr'], fp, 0, 0], r))
        if r:
            o['flags'] |= 4
            if cbs[o['type']]:
                kids.append(kid(cbs[o['type']], [o['addr']]))
    return {'args': [player], 'words': c.w, 'kids': kids}


def seeds(_):
    rnd = random.Random(2049)
    out = []
    tries = 0
    while len(out) < 600 and tries < 20000:
        tries += 1
        s = build(rnd)
        if s is not None:
            out.append(s)
    # the far-bound comparisons of an internal node at equality (z <= y, x < px): car at (1.5, 0, 7), the child's bounds equal or beside it
    for special in 'abcd':
        n = 0
        while n < 40 and tries < 40000:
            tries += 1
            s = build(rnd, special)
            if s is not None:
                out.append(s)
                n += 1
    return out
