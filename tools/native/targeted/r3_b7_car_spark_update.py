"""Seeds for car_spark_update_tire0..3 (0x8008BB8C, 0x8008BD9C, 0x8008BA84, 0x8008BC94): in the 22 sessions the car flag words never have the tire
bits of tires 1 to 3 set (and tire 0's speed never sits exactly on 21), so the effect-on branch with its node placement (LookInDir, mat3_scale), the
flicker frame advance and the random reload have no recording for them. Entry only (seed_cases.py, run with r2_b4_seed.py): the slot, the car and
physics words the function reads, the table words, and the callee log it declares (the node calls are made through the registry, so the log is the
sequence of scene_node_show / scene_node_hide / LookInDir / mat3_scale / model_part_set that the state machine of the helper implies; the reference
records the result and drops a seed whose calls differ). The seed (random reload) is advanced by the LCG of the game's rand."""
import itertools
import struct

KIND_F = 102
SHOW, HIDE, LOOK, SCALE, PART = 0x8008B0D8, 0x8008AE8C, 0x8008B4C4, 0x8008B32C, 0x8008B000
GSTATE, SEED, KSPARK = 0x801174B4, 0x8011735C, 0x80123890
CARDATA, CARS, MODELS, XFORMS, TEXFRAMES, PARTS = 0x80152818, 0x8014A250, 0x8012E700, 0x8015F740, 0x801427C0, 0x80161368
# tire -> (slot of the car's table, flag mask, V (x, y, z) offsets in the car record, k_spark word, radius offset in the physics record, sign of the x offset)
TIRES = {
    0: (3, 0x80, (176, 180, 184), KSPARK + 4, 1072, +1),
    1: (1, 0x100, (188, 192, 196), KSPARK + 12, 1164, -1),
    2: (4, 0x4000, (200, 204, 208), KSPARK + 0, 1256, +1),
    3: (2, 0x2000, (212, 216, 220), KSPARK + 8, 1348, -1),
}


def fb(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


def f32(x):
    return struct.unpack('<f', struct.pack('<f', x))[0]


def lcg(s):
    return (s * 1103515245 + 12345) & 0xFFFFFFFF


def one(D, tire, car, enable, g8, state, bit, speed, seed0):
    slot_no, mask, vo, kword, radoff, sign = TIRES[tire]
    slot = CARDATA + 952 * car + 272 + 24 * slot_no
    handle = 5 + tire
    xf = XFORMS + 48 * (3 + tire)
    cd = CARDATA + 952 * car
    rec = CARDATA - CARDATA + CARS + 2056 * car
    words = {GSTATE: 8 if g8 else 0, SEED: seed0,
             slot + 4: ((state & 0xFFFF) << 16) | handle, slot + 8: (car & 0xFFFF) << 16,
             cd + 232: mask if bit else 0,
             rec + 1008: fb(speed), rec + radoff: fb(0.5), kword: fb(0.25),
             MODELS + 68 * handle + 8: xf,
             TEXFRAMES + 388: 0x0BCD0000}
    for k in range(3):
        words[cd + vo[k]] = fb(1.5 + k)
        words[cd + 164 + 4 * k] = fb(0.25 * (k + 1))
    for k in range(5):
        words[PARTS + 4 * k] = ((0x1100 + 2 * k) << 16) | (0x1101 + 2 * k)
    lvl = int(speed)
    flag = lvl >= 21 and bool(bit)
    kids = []

    def show(on):
        kids.append(D.kid(SHOW, [handle, 0, 15]) if on else D.kid(HIDE, [handle, 1, 15]))

    def place():
        kids.append(D.kid(LOOK, [xf + 36, xf]))
        if lvl < 100:
            kids.append({'addr': SCALE, 'args': [(D.KIND_I, xf), (D.KIND_I, xf), (KIND_F, fb(f32(lvl) / f32(100.0)))], 'ret': (0, 0, 0, 0), 'chg': [], 'in': []})

    st = state
    seed = seed0
    hide = True
    if enable and not g8:
        hide = False
        if st < 0:
            if not flag:
                hide = True
            else:
                st = 0
                place()
        elif flag:
            place()
            st += 1
            if st >= 3:
                seed = lcg(seed)
                r = (seed >> 16) & 32767
                st = int(f32(f32(f32(r) * f32(4.0)) / f32(32768.0)) + f32(2.0))
        elif st >= 4:
            st = 3
        else:
            st -= 1
        if not hide:
            if st >= 6:
                st = 5
            show(st >= 0)
            if st >= 0:
                tex = 0x0BCD
                part = [(0x1101 + 2 * k) for k in range(5)]
                # the part table is the ten halfwords at 0x80161368: word k holds entries 2k (high) and 2k + 1 (low)
                words[PARTS + 4 * (st // 2)] = words[PARTS + 4 * (st // 2)]
                half = ((words[PARTS + 4 * (st // 2)] >> 16) if st % 2 == 0 else (words[PARTS + 4 * (st // 2)] & 0xFFFF))
                kids.append(D.kid(PART, [tex, 0, half]))
                return {'args': [slot, enable], 'words': words, 'kids': kids}
    show(False)
    return {'args': [slot, enable], 'words': words, 'kids': kids}


def seeds_for(D, tire):
    out = []
    for car, enable, g8, state, bit, speed, seed0 in itertools.product((0, 3), (0, 1), (0, 1), (-1, 0, 1, 2, 3, 4, 5, 6), (0, 1),
                                                                      (20.5, 21.0, 60.0, 99.5, 100.0), (0, 777)):
        out.append(one(D, tire, car, enable, g8, state, bit, speed, seed0))
    return out


def seeds_t0(D):
    return seeds_for(D, 0)


def seeds_t1(D):
    return seeds_for(D, 1)


def seeds_t2(D):
    return seeds_for(D, 2)


def seeds_t3(D):
    return seeds_for(D, 3)
