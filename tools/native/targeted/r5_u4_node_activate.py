"""Seeds for venue_object_node_activate (0x800AB7D8), round 5 U4-venue-objects. No session calls it on its own (the originals held private copies inside
venue_object_spawn_node and venue_placements_spawn), so the cases come from here: entry words (the node, its descriptor row, the category pools and
tables, the body table, the effect free list) and the callee log a model of the original's flow expects. The reference records the result
(seed_cases.py); a seed whose callee calls differ from the log is dropped.

Run: seed_cases.py --cases DIR --ref-tree REFTREE --fn venue_object_node_activate --spec this.py --dc-tree game
"""
import random
import struct

TEMPLATE = {'addr': 0x800AB7D8, 'sym': b'venue_object_node_activate', 'ret': 'v'}

DESC = 0x80117530
STRIDE = 0x80117510
STATIC = 0x80118DDC
NEXT = 0x80150E98
BASE = 0x80150E68
GSTATE = 0x801174B4
BODIES = 0x80150F38
BODY_COUNT = 0x80150F80
FREELIST = 0x801391F0
EFFECT_FREE = 0x801392C8
MODELS = 0x8012E700
TEXFRAMES = 0x801427C0
SCENES = 0x801392D0
NODE = 0x8014D280
EFFECT = 0x80138880
SP = 0x8081A000

MAT3_COPY, ALLOC, BODY_SET = 0x8008D6B0, 0x80090284, 0x800AB750
CALLBACK = 0x8010DF90


def fbits(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


def seeds(D):
    rnd = random.Random(0x4E0DE5)
    out = []
    for n in range(240):
        battle = rnd.random() < 0.25
        cat = rnd.choice([0, 1, 2, 4, 4, 5, 6, 7])
        kind = rnd.choice([4, 4, 6, 0])
        flags = rnd.choice([0, 2, 6, 8, 10, 14, 0x4000, 0x4008, 0x400A, 0x400E, 0x4002])
        elem = rnd.randrange(0, 5)
        node_flags = rnd.choice([0, 8, 16, 24])
        tex = rnd.choice([-1, 3, 7])
        typ = 5
        node = NODE + 112 * (n % 128)
        w = {}
        # descriptor row `typ`
        d = DESC + 48 * typ
        w[d + 8] = CALLBACK
        w[d + 12] = 0x80119000 + n
        w[d + 16] = (kind & 0xFFFF) << 16 | flags
        w[d + 20] = 0
        w[d + 22 - 2] = w[d + 20]
        w[d + 20] = (0 << 16) | 0
        # +22 category (s8), +23 element (s8): the word at +20 holds shape (high half) and category / element (low half)
        w[d + 20] = (3 & 0xFFFF) << 16 | (cat & 0xFF) << 8 | (elem & 0xFF)
        w[d + 24] = fbits(float(rnd.choice([0, 1, 2, 5, 10])))
        for c in range(8):
            w[STRIDE + (c & ~3)] = w.get(STRIDE + (c & ~3), 0)
        stride = [12, 12, 24, 104, 72, 136, 76, 0]
        for c in (0, 4):
            w[STRIDE + c] = stride[c] << 24 | stride[c + 1] << 16 | stride[c + 2] << 8 | stride[c + 3]
        for c in range(8):
            w[NEXT + 4 * c] = 0x80383000 + 0x100 * c
            w[BASE + 4 * c] = 0x80383000 + 0x100 * c
        for c in range(11):
            w[STATIC + 4 * c] = 0x80118D70 + 0x40 * c
        w[GSTATE] = 0x400000 if battle else 0
        # the node
        w[node + 4] = node_flags << 24
        w[node + 12] = rnd.randrange(1, 100)
        w[node + 16] = typ << 16
        w[node + 88] = (tex & 0xFFFF) << 16
        w[node + 100] = rnd.choice([0, 1, 2]) << 16
        w[node + 20 + 0] = 0
        w[BODY_COUNT] = rnd.choice([0, 1, 3])
        w[BODIES] = 0x80384000
        w[FREELIST] = 0
        w[EFFECT_FREE] = EFFECT + 24 * 3
        # scene (category 4 not in battle with the pooled flag): scene records
        w[SCENES] = 0x80385000
        for k in range(3):
            w[0x80385000 + 36 * k + 16] = rnd.choice([0, 16, 32])
        # pickup slots (battle, category 5): some busy
        if battle and flags & 8 and cat == 5:
            for s in range(17):
                busy = rnd.random() < 0.4 and n % 3
                base = 0x80383000 + 0x100 * 5 + 136 * s
                w[base] = 0xFFFFFFFF
                w[base + 4] = 0xFFFFFFFF if not (rnd.random() < 0.2) else 5
                w[base + 8] = 0xFFFFFFFF
                w[base + 132] = (1 if busy else 0)
        kids = []
        node_index = w[node + 100] >> 16 & 0xFF
        # model of the flow
        if not battle:
            if kind == 4:
                idx = w[BODY_COUNT]
                node_index = idx
                kids.append(D.kid(MAT3_COPY, [0x8011418C, w[BODIES] + idx * 64 + 4]))
        if tex != -1:
            pass
        if flags & 2:
            kids.append(D.kid(ALLOC, [], EFFECT + 24 * 3, chg=[(EFFECT + 24 * 3 + 4, 0), (EFFECT + 24 * 3, 0)]))
            if (flags & 4):
                kids.append(D.kid(CALLBACK, [node]))
        if flags & 0x4000:
            if (node_flags & 16) == 0:
                kids.append(D.kid(CALLBACK, [node]))
            else:
                kids.append(D.kid(BODY_SET, [node_index, SP - 16, node + 68, node + 20]))
        out.append({'args': [node], 'words': w, 'kids': kids})
    return out
