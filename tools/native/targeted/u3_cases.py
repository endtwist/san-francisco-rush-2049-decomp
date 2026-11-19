#!/usr/bin/env python3
"""tools/native/targeted/u3_cases.py CASES_DIR -- targeted cases of the U3-handports callees that no session calls.

  race_car_reset (0x800E543C)               the paths the sessions never take (they only reset in place, action 0): the elimination exit
                                            (action 2 with the elimination rule set), the same with the car already excluded, a respawn
                                            (action != 0) in game modes 2 and others, a negative excluded byte, and a battle-arena slot (kind 6)
                                            with the speed above, at and below 44
  car_orientation_renormalize (0x800CF290)  the three rows of the car's orientation matrix, each scaled by the callee's inverse length
                                            (0x8008B424, answered with a chosen value) times 1.00025: ordinary rows, the unit row, a
                                            zero row (inverse length infinite), a negative row, in car slots 0 and 3

Reads one recording of another function from CASES_DIR/*/<addr>.dcc for the record header (stack pointer, symbol) and writes
CASES_DIR/targeted/<addr>.dcc. The exit words are computed here in float32 from the rule above;
`diffcheck --cases CASES_DIR --tree REFTREE FUNCTION` without --state runs them against the unconverted port, which has to pass
every one before the native code is checked or mutated against them.
"""
import glob
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dcc_lib as D  # noqa: E402

CARS = 0x14A250          # physical base of cars[], stride 0x808
CARSTRIDE = 0x808
MAT = 0x2EC              # the 3x3 orientation matrix: rows at +0x2EC, +0x2F8, +0x304


def f32(x):
    """x rounded to float32 (a product of two float32 values is exact in a double, so one rounding is the float32 product)"""
    return struct.unpack('<f', struct.pack('<f', x))[0]


K_RENORM = struct.unpack('<f', struct.pack('<I', 0x3F800831))[0]


def f32bits(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


def header(cases, addr):
    for f in sorted(glob.glob(os.path.join(cases, '*', '%08X.dcc' % addr))):
        r = D.read(f)
        if r:
            return r[0]
    sys.exit('u3_cases: no recording of 0x%08X under %s' % (addr, cases))


def renormalize(h, out):
    rows = [
        (3, [(1.0, 0.0, 0.0), (0.0, 1.0, 0.0), (0.0, 0.0, 1.0)], [1.0, 1.0, 1.0]),
        (0, [(0.6, 0.8, 0.0), (-0.8, 0.6, 0.0), (0.0, 0.0, 1.0)], [1.0, 1.0, 1.0]),
        (0, [(0.5, -0.25, 0.75), (1.5, 2.5, -3.5), (-0.125, 0.0625, 9.0)], [0.5, 0.25, 2.0]),
        (3, [(2.0, 4.0, 8.0), (0.0, 0.0, 0.0), (-1.0, -2.0, -4.0)], [0.125, 2.0 ** 100, 3.0]),
        (3, [(0.3, 0.5, 0.7), (0.11, 0.13, 0.17), (0.19, 0.23, 0.29)], [1.25, 1.75, 2.25]),
    ]
    seq = 1
    for slot, m, inv in rows:
        base = CARS + slot * CARSTRIDE + MAT
        words = {0x124118 + 4 * i: (0x3F800831, 0x3F800831) for i in range(3)}   # the rodata constants the port reads
        calls = []
        for r in range(3):
            k = f32(f32(inv[r]) * K_RENORM)
            for c in range(3):
                a = base + 12 * r + 4 * c
                x = f32(m[r][c])
                y = f32(x * k)
                words[a] = (f32bits(x), f32bits(y))
            kid = D.kid(0x8008B424, [0x80000000 | (base + 12 * r)], 0)
            kid['ret'] = (0, 0, f32bits(inv[r]), 0)
            calls.append(kid)
        out.append(D.case(h, [0x80000000 | (CARS + slot * CARSTRIDE)], words, calls, seq))
        seq += 1


KIND_F = 102          # 'f': a float argument (the bits in the low 32 bits)
RECS, RECSTRIDE = 0x152818, 0x3B8
SLOTS = 0x153E88
ELIM, MODE, RUNNING = 0x142760, 0x14A110, 0x1525F0
WHEEL_WORDS = (0x598, 0x594, 0x804, 0x53C, 0x538, 0x800, 0x4E0, 0x4DC, 0x7FC, 0x7F8, 0x480, 0x484)


def reset_cases(h, out):
    """race_car_reset(action, index): entry words and the exit words the documented behaviour gives; the unconverted port decides
    whether this description is right"""
    seq = [1]

    def one(action, idx, elim, excl, mode, slot7c6, kind, speed, cam_sel, clear=1):
        car = CARS + idx * CARSTRIDE
        rec = RECS + idx * RECSTRIDE
        slot = SLOTS + idx * 8
        w = {}

        def put(a, e, x):
            w[a] = (e & 0xFFFFFFFF, x & 0xFFFFFFFF)

        kids = []
        put(ELIM, (elim & 0xFF) << 24, (elim & 0xFF) << 24)
        put(rec + 0x358, ((clear & 0xFF) << 24) | ((excl & 0xFF) << 16), 0)       # exit set below
        time_bits = f32bits(10.5 + idx)
        if elim != 0 and excl == 0 and action == 2:
            put(rec + 4, time_bits, time_bits)
            put(rec + 0x358, ((clear & 0xFF) << 24) | ((excl & 0xFF) << 16), ((clear & 0xFF) << 24) | (1 << 16))
            put(car + 0x640, 0x01000000, 0)
            put(car + 0x71C, 0x00050007, 0x00010007)
            k = D.kid(0x800D1CE0, [idx], 0)
            k['args'].append((KIND_F, time_bits))
            kids.append(k)
            return D.case(h, [action, idx], w, kids, next_seq())
        ex_excl = 0 if excl < 0 else excl
        put(rec + 0x358, ((clear & 0xFF) << 24) | ((excl & 0xFF) << 16), (0 << 24) | ((ex_excl & 0xFF) << 16))
        put(car + 0x71C, 0x00050007, 0x00000007)
        put(MODE, mode, mode)
        put(slot + 4, 0x11000000 | (cam_sel << 16) | (kind & 0xFF), 0x11000000 | (cam_sel << 16) | (kind & 0xFF))
        if action == 0:
            put(car + 0x6D0, 0x00090003, ((0 if mode == 2 else cam_sel) << 16) | 0x0003)
            kids.append(D.kid(0x800C4F68, [0, 0x80000000 | car, 0], 0))
        else:
            cam = 6 if mode == 2 else (idx + 6)
            put(car + 0x6D0, 0x00090003, (cam << 16) | 0x0003)
        kids.append(D.kid(0x800D3B28, [0x80000000 | car], 0))
        for i, o in enumerate(WHEEL_WORDS):
            put(car + o, 0x3F800000 + 0x1000 * (i + 1), 0)
        put(car + 0x7C4, 0x11110000 | (slot7c6 & 0xFFFF), 0x11110000 | (slot7c6 & 0xFFFF))
        if mode != 2 or slot7c6 == 0:
            kids.append(D.kid(0x800D5E64, [0x80000000 | car], 0))
        if kind == 6:
            put(car + 0x6BC, speed, speed)
            if action != 0:
                put(car + 0x730, 0x05000000, (2 if float(speed - (1 << 32) if speed & 0x80000000 else speed) >= 44.0 else 1) << 24)
            put(rec + 0x364, f32bits(2.75), 0)
        put(RUNNING, 0x00000000, 0x00010000)
        return D.case(h, [action, idx], w, kids, next_seq())

    def next_seq():
        seq[0] += 1
        return seq[0]

    #            action idx elim excl mode slot7c6 kind speed cam_sel
    out.append(one(2, 0, 1, 0, 0, 0, 0, 0, 3))        # elimination exit
    out.append(one(2, 2, 1, 0, 1, 0, 0, 0, 3))
    out.append(one(2, 0, 1, 1, 0, 0, 0, 0, 3))        # already excluded: respawn with the replay camera
    out.append(one(2, 1, 0, 0, 0, 0, 0, 0, 3))        # rule off: respawn
    out.append(one(1, 0, 0, -1, 0, 0, 0, 0, 3))       # a negative excluded byte is cleared
    out.append(one(1, 3, 0, 0, 2, 0, 0, 0, 2))        # respawn in game mode 2, slot field zero: camera 6, sounds start
    out.append(one(1, 1, 0, 0, 2, 5, 0, 0, 2))        # slot field set: no sounds
    out.append(one(0, 1, 0, 0, 2, 7, 0, 0, 2))        # in place in game mode 2: camera 0
    out.append(one(0, 2, 0, 0, 0, 0, 0, 0, 4))        # in place, camera from the slot
    for sp in (43, 44, 45, 0x7FFFFFFF, -50 & 0xFFFFFFFF):
        out.append(one(1, 1, 0, 0, 0, 0, 6, sp, 2))   # battle-arena slot: gear by speed
    out.append(one(0, 2, 0, 0, 0, 0, 6, 100, 2))      # in place on an arena slot: gear unchanged


def main():
    cases = sys.argv[1]
    h = header(cases, 0x800E31D4)
    out = []
    # the header's origin string is the file that registers the recorded port: physai_adapters.c, as for 0x800E31D4
    renormalize(dict(h, addr=0x800CF290), out)
    d = os.path.join(cases, 'targeted')
    os.makedirs(d, exist_ok=True)
    D.write(os.path.join(d, '800CF290.dcc'), out)
    print('wrote %d cases of 0x800CF290 in %s' % (len(out), d))
    rr = []
    reset_cases(dict(header(cases, 0x800E543C), addr=0x800E543C), rr)
    D.write(os.path.join(d, '800E543C.dcc'), rr)
    print('wrote %d cases of 0x800E543C in %s' % (len(rr), d))


if __name__ == '__main__':
    main()
