"""Seeds for controls (0x800E3430): no session calls it (the car controls run inside the physics step, which is outside the recorded calls of the function). The
argument is a car record (0x8014A250 + 2056 * k). The car's player record is game_car[car.slot] (0x80152818 + 952 * slot; its place_locked byte +0xEF); the
call reads the model time (+0x718), the steering gain (+0x3C4) and wheel (+0x720), the clutch (+0x724), throttle (+0x72C), brake (+0x728) and gear byte
(+0x730) inputs, automatic transmission (byte +0xA), the flags word (+0x710), the four brake gains (+0x3DC..) and tyre speeds (+0x478, +0x4D4, +0x530, +0x58C),
and the race-over bytes (0x80152718, 0x8013FECB), and writes dt (+0x634), idt (+0x638), steer angle (+0x3B0), clutch, throttle, brake, gear / commanded gear
(halfwords of the word +0x3F4) and the four torques (+0x3B4..). Seeds: the place lock 0, 1 (exact: throttle zero), 2, -1 and 0x80; race_over_b and race_over set or
clear; brake inputs around 0.99 (0.98999995, 0.99, 0.9900001), 0, 1, above 1, negative, NaN; model times 0, 1/60 and others (1/dt of zero is infinity); flags
word negative, zero, positive; automatic transmission on and off with gear bytes -1, 0, 1, 6, 0x7F and 0x80; tyre speeds at 0, +-1.9999999, +-2, +-2.0000002, +-5,
+-9.999999, +-10, +-10.000001, +-100, -0.0 and a NaN, with positive and negative brake gains; the car and slot indices 0 to 5 (slot differs from the car index in
some seeds). Entry only; the reference records the result (seed_cases.py)."""
import struct

TEMPLATE = {'addr': 0x800E3430, 'sym': b'controls', 'ret': 'v', 'sp': 0x8081A000}
CARS, CAR_STRIDE = 0x8014A250, 2056
GCAR, GCAR_STRIDE = 0x80152818, 952
RACE_OVER_B, RACE_OVER = 0x80152718, 0x8013FEC8      # race_over.flag is the last byte of the word at 0x8013FEC8
ANGVEL = (0x478, 0x4D4, 0x530, 0x58C)
GAINS = (0x3DC, 0x3E0, 0x3E4, 0x3E8)
TORQUE = (0x3B4, 0x3B8, 0x3BC, 0x3C0)


def fb(x):
    return x if isinstance(x, int) else struct.unpack('>I', struct.pack('>f', x))[0]


def seed(k=0, slot=0, dt=1.0 / 60.0, gain=0.5, steer=0.25, clutch=0.125, gas=0.75, brake=0.5, gear=2, auto=0, last=1, locked=0, rob=0, ro=0,
         angvel=(0.0, 3.0, -3.0, 12.0), gains=(100.0, 110.0, 120.0, 130.0), cur_gear=0x00030004):
    c = CARS + CAR_STRIDE * k
    w = {c + 0x634: 0x3F000001, c + 0x638: 0x3F000002, c + 0x3B0: 0x3F000003, c + 0x3CC: 0x3F000004, c + 0x3D0: 0x3F000005, c + 0x3D4: 0x3F000006,
         c + 0x3F4: cur_gear,
         c + 0x718: fb(dt), c + 0x3C4: fb(gain), c + 0x720: fb(steer), c + 0x724: fb(clutch), c + 0x72C: fb(gas), c + 0x728: fb(brake),
         c + 0x730: (gear & 0xFF) << 24, c + 0x8: (auto & 0xFF) << 8, c + 0x710: last & 0xFFFFFFFF, c + 0x7C4: slot & 0xFFFF,
         GCAR + GCAR_STRIDE * slot + 0xEC: locked & 0xFF, RACE_OVER_B: (rob & 0xFF) << 24, RACE_OVER: ro & 0xFF}
    for i in range(4):
        w[c + TORQUE[i]] = 0x3F800000 + i
        w[c + GAINS[i]] = fb(gains[i])
        w[c + ANGVEL[i]] = fb(angvel[i])
    return {'args': [c], 'words': w}


def seeds(_):
    out = []
    # the place lock, the race-over bytes
    for locked in (0, 1, 2, 0xFF, 0x80):
        for rob in (0, 1, 0xFF):
            for ro in (0, 1, 0xFF):
                out.append(seed(locked=locked, rob=rob, ro=ro, brake=0.6, gas=0.9))
    # the brake input around 0.99
    for brake in (0.0, 0.5, 0.98999995, 0.99, 0.9900001, 1.0, 5.0, -1.0, 0x7FC00000):
        for locked in (0, 1):
            out.append(seed(brake=brake, locked=locked))
        out.append(seed(brake=brake, ro=1))
    # gears
    for auto in (0, 1, 0x80):
        for gear in (0xFF, 0, 1, 6, 0x7F, 0x80):
            for last in (1, 0, -1, 0x7FFFFFFF, -0x80000000):
                out.append(seed(auto=auto, gear=gear, last=last))
    # model time
    for dt in (0.0, 1.0 / 60.0, 0.001, 1.0, -0.5, 1.0e-30, 3.0e38, 0x80000000):
        out.append(seed(dt=dt))
    # steering and the inputs
    for gain, steer in ((0.0, 1.0), (1.5, -0.75), (-2.0, 0.5), (1.0e20, 1.0e20)):
        out.append(seed(gain=gain, steer=steer, clutch=gain, gas=-steer))
    # tyre speeds and brake gains
    vals = (0.0, -0.0, 1.0, 1.9999999, 2.0, 2.0000002, 5.0, 9.999999, 10.0, 10.000001, 100.0, -1.0, -1.9999999, -2.0, -2.0000002, -5.0, -9.999999,
            -10.0, -10.000001, -100.0, 0x7FC00000)
    for i, v in enumerate(vals):
        for brake in (0.5, 1.0):
            av = [v, vals[(i + 5) % len(vals)], vals[(i + 11) % len(vals)], vals[(i + 17) % len(vals)]]
            out.append(seed(angvel=av, brake=brake, gains=(100.0 + i, -50.0 - i, 0.0, 1.0e3)))
    # the car and slot indices
    for k in range(6):
        for slot in range(6):
            if k == slot or (k + slot) % 3 == 0:
                out.append(seed(k=k, slot=slot, locked=1 if slot % 2 else 0, brake=0.4 + 0.1 * k, gear=slot))
    return out
