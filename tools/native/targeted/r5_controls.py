"""Seeds for controls (0x800E3430), round 5 U10 (a NOCASES physics function; no recorded session calls it through the registry). The function copies the player's inputs
into the car and derives the four brake torques. Entry only: the car pointer (one of the six cars of the array, other slots than the pointer's own index too), the car's
words the function reads (slot, model time, steer gain, steer, clutch / gas / brake / gear inputs, automatic transmission byte, last time, four brake gains, four tyre angular
velocities) and the three globals it reads (race_over_b, race_over.flag, the place-locked byte of the car's slot record).
Families: place_locked 0 / 1 / 2 (only 1 zeroes the throttle by the first test, any non-zero locks the brake), race_over_b zero / non-zero, race_over.flag zero / non-zero (each alone and
together with the lock), the brake input exactly at 0.99 (0x3F7D70A4), one ulp above and below, 1.0, 0, negative and above 1, the automatic transmission byte 0 / 1 / 2 / -1,
the last time -1 / 0 / 1 / minimum (the neutral override), the angular velocities of every tyre at 0, -0, +-1.9999, +-2, +-2.0001, +-9.9999, +-10, +-10.0001, large and tiny, signs of
gain and brake, model time 0 (the reciprocal is infinite), +-1/60 and other values. No NaN is seeded (the sign of a NaN is not defined by the C source). The reference records the result (seed_cases.py)."""
import random
import struct
import r5_u10_lib as L

TEMPLATE = {'addr': 0x800E3430, 'sym': b'controls', 'ret': 'v', 'sp': 0x8081A000}
CARS, CS = 0x8014A250, 0x808
GCAR, GS = 0x80152818, 952
RACE_OVER_B = 0x80152718
RACE_OVER_FLAG = 0x8013FECB
OFF = dict(slot=0x7C6, dt=0x718, gain=0x3C4, steer=0x720, clutch=0x724, gas=0x72C, brake=0x728, gear=0x730, auto=0xA, last=0x710,
           bg=(0x3DC, 0x3E0, 0x3E4, 0x3E8), av=(0x478, 0x4D4, 0x530, 0x58C))


def bits(x):
    return struct.unpack('>I', struct.pack('>f', x))[0]


def put(w, addr, size, v):
    wa = addr & ~3
    sh = 32 - 8 * ((addr & 3) + size)
    m = ((1 << (8 * size)) - 1) << sh
    w[wa] = (w.get(wa, 0) & ~m & 0xFFFFFFFF) | ((v << sh) & m)


def build(slot, car_i=None, locked=0, over_b=0, over=0, dt=1 / 60, gain=0.5, steer=0.25, clutch=0.0, gas=0.8, brake=0.0, gear=2, auto=1, last=5,
          bg=(10.0, 11.0, 12.0, 13.0), av=(0.0, 3.0, -3.0, 50.0)):
    ci = slot if car_i is None else car_i
    car = CARS + CS * ci
    w = {}
    put(w, car + OFF['slot'], 2, slot & 0xFFFF)
    for k, v in (('dt', dt), ('gain', gain), ('steer', steer), ('clutch', clutch), ('gas', gas), ('brake', brake)):
        w[car + OFF[k]] = bits(v)
    put(w, car + OFF['gear'], 1, gear & 0xFF)
    put(w, car + OFF['auto'], 1, auto & 0xFF)
    w[car + OFF['last']] = last & 0xFFFFFFFF
    for i in range(4):
        w[car + OFF['bg'][i]] = bits(bg[i])
        w[car + OFF['av'][i]] = bits(av[i])
    put(w, GCAR + GS * slot + 0xEF, 1, locked & 0xFF)
    put(w, RACE_OVER_B, 1, over_b & 0xFF)
    put(w, RACE_OVER_FLAG, 1, over & 0xFF)
    return {'args': [car], 'words': w, 'kids': []}


def seeds(_):
    out = []
    rng = random.Random(5)
    # the mode flags, every combination, at slot 0 and 5, the brake input below / at / above 0.99, and the transmission byte
    b99 = struct.unpack('>f', struct.pack('>I', 0x3F7D70A4))[0]
    below = struct.unpack('>f', struct.pack('>I', 0x3F7D70A3))[0]
    above = struct.unpack('>f', struct.pack('>I', 0x3F7D70A5))[0]
    for slot in (0, 5):
        for locked in (0, 1, 2, -1):
            for over_b in (0, 1, -1):
                for over in (0, 1, 2):
                    for auto in (0, 1, 2, -1):
                        out.append(build(slot, locked=locked, over_b=over_b, over=over, auto=auto, brake=0.4, gear=rng.choice([-1, 0, 1, 2, 5])))
    for slot in range(6):
        for brake in (b99, below, above, 1.0, 0.0, -0.0, -1.0, 2.5, 0.5, 0.98999, 0.9900001):
            for auto in (0, 1):
                out.append(build(slot, brake=brake, auto=auto, gear=slot - 2))
    # a pointer that is not the slot's own car (the slot word names the record read)
    for slot in (1, 4):
        out.append(build(slot, car_i=0, locked=1))
        out.append(build(slot, car_i=3, brake=0.7))
    for last in (-1, 0, 1, -0x80000000, 0x7FFFFFFF, -2, 100):
        for auto in (0, 1):
            for locked in (0, 1):
                out.append(build(2, last=last, auto=auto, locked=locked, brake=0.2, gear=3))
    # the tyre roll-off factor: every tyre at every threshold value
    vals = [0.0, -0.0, 1.0, -1.0, 1.9999, -1.9999, 2.0, -2.0, 2.0001, -2.0001, 2.5, -2.5, 9.9999, -9.9999, 10.0, -10.0, 10.0001, -10.0001, 100.0, -100.0, 1e-30, -1e-30,
            3.75, -7.125, 1e6, -1e6]
    for t in range(4):
        for v in vals:
            for brake in (0.0, 0.5, 1.0):
                av = [rng.uniform(-20, 20) for _ in range(4)]
                av[t] = v
                bg = [rng.uniform(-100, 400) for _ in range(4)]
                out.append(build(3, brake=brake, av=av, bg=bg))
    # clutch / gas / steer / gain / dt values, signs and magnitudes
    for dt in (0.0, -0.0, 1 / 60, -1 / 60, 0.5, 1e-9, 1e9, 3.0):
        for gain in (0.0, 0.5, -2.0, 1e6):
            out.append(build(1, dt=dt, gain=gain, steer=rng.uniform(-1, 1), clutch=rng.uniform(-2, 2), gas=rng.uniform(-2, 2)))
    for _ in range(80):
        out.append(build(rng.randrange(6), car_i=rng.randrange(6), locked=rng.choice([0, 0, 1, 2]), over_b=rng.choice([0, 0, 1]), over=rng.choice([0, 0, 1]),
                         dt=rng.uniform(0.001, 0.1), gain=rng.uniform(-1, 1), steer=rng.uniform(-1, 1), clutch=rng.uniform(-1, 2), gas=rng.uniform(-2, 2),
                         brake=rng.choice([0.0, 0.5, 1.0, rng.uniform(-1, 2)]), gear=rng.randrange(-3, 8), auto=rng.choice([0, 1]), last=rng.choice([-1, 0, 5]),
                         bg=[rng.uniform(-50, 500) for _ in range(4)], av=[rng.choice([0.0, 1.0, 2.0, 9.0, 10.0, -2.0, -10.0, rng.uniform(-30, 30)]) for _ in range(4)]))
    return L.thin(out, 300)
