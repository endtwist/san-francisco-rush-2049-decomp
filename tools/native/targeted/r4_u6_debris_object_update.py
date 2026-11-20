"""Seeds for debris_object_update (0x8010E4E4): no session calls it. Mode 0 (the node is freed), the walk-disable word set, a running piece (the timer stays above 0, or reaches 0
exactly / below it) and the removal with the kind's 0x2000 flag set or clear, with several kinds, timers and velocities. The model is a TexAnimModel record at a heap address
whose data word points at the physics record (angular velocity, velocity). Entry only; the reference (the unconverted port) records the result (seed_cases.py)."""
import random
import struct

TEMPLATE = {'addr': 0x8010E4E4, 'sym': b'game/objects/debris_object_update.c', 'ret': 'v', 'sp': 0x8081A000}
SP = 0x8081A000
FP = (SP - 40) & ~7
NODES = 0x80138880
MODELS = 0x80200000
PHYS = 0x80210000
KINDS = 0x80117530
FREE_NODE, FREE_SCENE, POOL_RM, ROT = 0x8009079C, 0x80090088, 0x800AFA84, 0x800D03DC


def fb(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


def f32(x):
    return struct.unpack('<f', struct.pack('<f', x))[0]


def seeds(D):
    out = []
    rnd = random.Random(11202026)

    def one(mode, disable, k, ty, flags, timer, dt, pos, w, v):
        node = NODES + 24 * k
        m = MODELS + 0x100 * k
        ph = PHYS + 0x40 * k
        words = {0x8011ED04: 0, 0x801170FC: disable, 0x8002EB94: fb(dt), 0x80121DDC: fb(0.5), 0x80121DE0: fb(-2.0), 0x80121DE4: fb(1.25)}
        words[node + 12] = m
        words[node + 16] = fb(timer)
        words[m + 12] = 0x00000000 | (rnd.randint(0, 600) & 0xFFFF)          # +14: the scene node id (low half of +12)
        words[m + 16] = (ty & 0xFFFF) << 16                                    # +16: the kind
        for i in range(9):
            words[m + 20 + 4 * i] = fb(1.0 if i % 4 == 0 else 0.0)
        for i in range(3):
            words[m + 56 + 4 * i] = fb(pos[i])
        words[m + 108] = ph
        for i in range(3):
            words[ph + 4 * i] = fb(w[i])
            words[ph + 12 + 4 * i] = fb(v[i])
        words[KINDS + 48 * ty + 16] = flags & 0xFFFF                             # +18: the low half of the word at +16
        kids = []
        sid = words[m + 12] & 0xFFFF
        if mode == 0:
            kids.append(D.kid(FREE_NODE, [node, 1]))
        elif disable == 0:
            kids.append(D.kid(ROT, [FP + 24, m + 20]))
            if f32(f32(timer) - f32(dt)) <= 0.0:
                if flags & 0x2000:
                    kids.append(D.kid(FREE_SCENE, [sid, 0, 0]))
                kids.append(D.kid(POOL_RM, [0x80143FC8, m]))
                kids.append(D.kid(FREE_NODE, [node, 1]))
        out.append({'args': [node, mode], 'words': words, 'kids': kids})

    for n in range(160):
        mode = rnd.choice([0, 1, 1, 1, 2])
        disable = rnd.choice([0, 0, 0, 5])
        timer = rnd.choice([5.0, 0.0166, 0.02, 0.0, -1.0, 0.0334, 100.0])
        dt = rnd.choice([0.0166, 0.0334, 0.02])
        one(mode, disable, rnd.randint(0, 20), rnd.randint(0, 120), rnd.choice([0, 0x2000, 0x2001, 0x1FFF, 0xFFFF, 8]), timer, dt,
            [rnd.uniform(-100, 100) for _ in range(3)], [rnd.uniform(-3, 3) for _ in range(3)], [rnd.uniform(-9, 9) for _ in range(3)])
    # the timer at the frame time exactly (the removal test at 0) and a hair above / below
    for flags in (0, 0x2000):
        for t in (0.0166, 0.01661, 0.016599, 0.0334):
            one(1, 0, 3, 7, flags, t, 0.0166 if t < 0.02 else 0.0334, [1.0, 2.0, 3.0], [0.1, 0.2, 0.3], [1.0, 2.0, 3.0])
    return out
