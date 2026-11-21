"""Seeds for AnimateFlag (0x80109F54): the 22 sessions only call it while the marker is hidden (two or more laps left, or game mode 5), so the whole shown
path (the map scaling, the checkpoint position, the animation timer, stat_race_update) and most of the hiding conditions are never executed.

Entry only, from a fixed random generator (nothing of the recordings is copied): the player count 1..5, laps left -1..3, the game mode 0..7, the map option,
gstate bit 8, the blit's hide byte, width, frame and timer, the walk-disable word, the frame time (as float bits), the mirror byte, the map bounds (both
aspect cases and the equal case), the texture size, the map origins, the finish checkpoint index and its position. The callee log is predicted from the
control flow (UpdateBlit on a change of the hide byte, stat_race_update with the frame and the width when shown); the harness drops a seed whose reference
calls differ, and the reference (unconverted port) records the result. Write with seed_cases.py:
  seed_cases.py --cases DIR --ref-tree REF --fn 0x80109F54 --spec r5_B1_AnimateFlag.py --tree game"""
import random
import struct

TEMPLATE = {'addr': 0x80109F54, 'sym': b'AnimateFlag', 'ret': 'i'}
UPDATE = 0x80094EC8
STAT = 0x800FE5B0
NODE = 0x80147610
N_SEEDS = 700


def f32(x):
    return struct.unpack('>I', struct.pack('>f', x))[0]


def rf(x):
    return struct.unpack('>f', struct.pack('>f', x))[0]


def s16(v):
    return v & 0xFFFF


def seeds(D):
    rnd = random.Random(20261121)
    out = []
    for n in range(N_SEEDS):
        w = {}
        np_ = rnd.choice([1, 1, 2, 3, 4, 4, 5])
        laps = rnd.choice([-1, 0, 0, 1, 1, 2, 3])
        gm = rnd.choice([0, 1, 2, 3, 4, 5, 6, 7])
        opt = rnd.choice([0, 1, 1, 1])
        gst = rnd.choice([0, 0, 8, 8 | 4194304, 4194304, 1])
        hide0 = rnd.choice([0, 1, 0xFF])
        width = rnd.choice([12, 16, 17, 21, 32])
        anim = rnd.choice([0, 1, 3, 4])
        timer = rnd.choice([-7, 0, 1, 16, 99, 100, 101, 500])
        walk = rnd.choice([0, 0, 0, 1])
        dt = rnd.choice([0.0, 0.016, 0.016, 0.0333, 0.1, 1.0])
        mirror = rnd.choice([0, 1])
        bounds = rnd.choice([(3000, -3000, 1200, -1200), (1000, -2000, 2500, -500), (500, 500 - 800, 300, 300 - 800), (400, -400, 400, -400),
                             (-100, -4100, 1100, -2900), (1500, 0, 4000, 1000)])
        tex = rnd.choice([72, 80, 96, 128])
        idx = rnd.choice([0, 1, 4, 9])
        px = rnd.uniform(bounds[1] - 300, bounds[0] + 300)
        pz = rnd.uniform(bounds[3] - 300, bounds[2] + 300)
        origins = [(rnd.randint(-20, 300), rnd.randint(-20, 200)) for _ in range(4)]

        w[0x80151AD0] = s16(np_) << 16
        w[0x80152014] = (laps & 0xFF) << 24
        w[0x8014A110] = gm
        w[0x80156BDC] = opt << 24
        w[0x801174B4] = gst
        w[0x80140A04] = mirror << 24
        w[0x801170FC] = walk
        w[0x8002EB94] = f32(dt)
        w[0x801407B4] = s16(bounds[0]) << 16
        w[0x801407D4] = s16(bounds[1]) << 16
        w[0x801407B8] = s16(bounds[2]) << 16
        w[0x801407D8] = s16(bounds[3]) << 16
        w[0x801161C4] = tex
        for i, (ox, oy) in enumerate(origins):
            w[0x801160A8 + 8 * i] = ox & 0xFFFFFFFF
            w[0x801160A8 + 8 * i + 4] = oy & 0xFFFFFFFF
        w[0x80151CEC] = s16(idx) << 16
        base = 0x80151CF4 + 80 * idx
        w[base] = f32(px)
        w[base + 8] = f32(pz)
        w[NODE + 0x14] = (width << 16) | width
        w[NODE + 0x18] = 0xFF000000 | (hide0 << 8) | 0x01
        w[NODE + 0x2C] = anim
        w[NODE + 0x30] = timer & 0xFFFFFFFF

        # predicted callee log
        kids = []
        hide1 = int(np_ >= 5 or laps >= 2 or gm in (4, 5, 6) or opt == 0)
        h0 = hide0 if hide0 < 0x80 else hide0 - 256
        if hide1 != h0:
            kids.append(D.kid(UPDATE, [NODE]))
        if not hide1:
            hide2 = int(gm == 1 or laps >= 2 or (gst & 8) != 0)
            if hide2 != 0:
                kids.append(D.kid(UPDATE, [NODE]))
            if not hide2:
                t = timer
                a = anim
                if walk == 0:
                    t = int(rf(rf(float(t)) - rf(rf(dt) * rf(1000.0))))
                if t <= 0:
                    a = (a + 1) % 5
                kids.append(D.kid(STAT, [NODE, a, width, width]))
        out.append({'args': [NODE], 'words': w, 'kids': kids})
    return out
