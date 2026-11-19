"""Seeds for car_spark_bottom_update (0x8008B964): the recorded calls rarely reach the placing branch of the flicker animation it drives (the
speed is mostly below 13). The slot callback decides the enable flag (speed >= 13 and either the scrape byte of the car state, +1601, is set
or bit 0x800 of the car record flags, +232, is) and hands the effect id 194 and the direction (0, record +216 plus 2 or the tire-3 radius,
record +220 minus 2) to its copy of car_spark_update. Seeds: the speed at 12.9 / 13 / 13.5 / 50 / 150 (and negative), the scrape byte 0 / 1 /
-1, the flags 0 / 0x800 / 0x7FF / 0xFFFFF7FF, the slot state -1 / 0 / 2 / 4, three cars, the update halfword 0 and 1, the tire-3 position and
radius as distinct floats (so each term of the direction shows in the transform the placing writes). Entry only; the reference records the
result (seed_cases.py)."""
import struct

TEMPLATE = {'addr': 0x8008B964, 'sym': b'car_spark_bottom_update', 'ret': 'v'}

CAR_DATA, CAR_STRIDE = 0x80152818, 952
CARS, CARS_STRIDE = 0x8014A250, 2056
MODELS, XFORMS = 0x8012E700, 0x8015F740
GSTATE, SEED = 0x801174B4, 0x8011735C
TEXFRAMES, TABLE = 0x801427C0, 0x80161368
SHOW, HIDE, SCALE, LOOK, PART = 0x8008B0D8, 0x8008AE8C, 0x8008B32C, 0x8008B4C4, 0x8008B000
TV = [0x1111, 0x2222, 0x3333, 0x4444, 0x5555, 0x6666, 0x7777, 0x8888, 0x9999, 0xAAAA]
EID = 194

F32 = struct.Struct('>f')
U32 = struct.Struct('>I')


def f32(x):
    return F32.unpack(F32.pack(x))[0]


def fb(x):
    return U32.unpack(F32.pack(x))[0]


def seeds(D):
    out = []

    def kfa(addr, args):
        k = D.kid(addr, [], 0)
        k['args'] = [((102, fb(v)) if t == 'f' else (D.KIND_I, v & 0xFFFFFFFF)) for t, v in args]
        return k

    def make(car, state, handle, update, mag, scrape, flags, rnd, xf):
        slot = CAR_DATA + car * CAR_STRIDE + 272 + 24 * 5
        rec = CARS + car * CARS_STRIDE
        cd = CAR_DATA + car * CAR_STRIDE
        obj = XFORMS + 48 * xf
        ty, tz, rad = 3.5 + car, -7.25 + car, 0.625 + car
        words = {slot + 4: ((state & 0xFFFF) << 16) | (handle & 0xFFFF), slot + 8: car << 16, GSTATE: 0,
                 MODELS + 68 * handle + 8: obj, SEED: rnd, rec + 1008: fb(mag), rec + 1600: (scrape & 0xFF) << 16,
                 rec + 1348: fb(rad), cd + 164: fb(1.5 + car), cd + 168: fb(-2.25), cd + 172: fb(40.0 + car),
                 cd + 216: fb(ty), cd + 220: fb(tz), cd + 232: flags & 0xFFFFFFFF}
        words[TEXFRAMES + (EID // 2) * 4] = ((0xA0A0 + EID) << 16) | (0xB0B0 + EID)
        for i in range(0, 10, 2):
            words[TABLE + 2 * i] = (TV[i] << 16) | TV[i + 1]
        tex = 0xA0A0 + EID
        speed = ((int(mag) + 0x8000) & 0xFFFF) - 0x8000
        on = 1 if (speed >= 13 and (scrape != 0 or (flags & 0x800))) else 0
        dy = f32(f32(ty) + (f32(2.0) if scrape != 0 else f32(rad)))
        dz = f32(f32(tz) - f32(2.0))
        kids = []
        st = state
        hidden_only = update == 0 or (st < 0 and not on)
        if not hidden_only:
            def place():
                kids.append(kfa(LOOK, [('i', obj + 36), ('i', obj)]))
                kids[-1]['chg'] = [((obj + 4 * i) & 0x1FFFFFFF, fb([1.0, 0, 0, 0, 1.0, 0, 0, 0, 1.0][i])) for i in range(9)]
                if speed < 100:
                    kids.append(kfa(SCALE, [('i', obj), ('i', obj), ('f', f32(f32(speed) / f32(100.0)))]))
            if st < 0:
                st = 0
                place()
            elif on:
                place()
                st += 1
                if st >= 3:
                    s2 = (rnd * 1103515245 + 12345) & 0xFFFFFFFF
                    r = ((s2 - (1 << 32) if s2 >= 1 << 31 else s2) >> 16) & 32767
                    st = int(f32(f32(f32(f32(r) * f32(4.0)) / f32(32768.0)) + f32(2.0)))
            elif st >= 4:
                st = 3
            else:
                st -= 1
            if st >= 6:
                st = 5
            if st >= 0:
                kids.append(kfa(SHOW, [('i', handle), ('i', 0), ('i', 15)]))
                kids.append(kfa(PART, [('i', tex), ('i', 0), ('i', TV[st])]))
            else:
                kids.append(kfa(HIDE, [('i', handle), ('i', 1), ('i', 15)]))
        if hidden_only or st < 0:
            kids.append(kfa(HIDE, [('i', handle), ('i', 1), ('i', 15)]))
        return {'args': [slot, update], 'words': words, 'kids': kids}

    xf = 3
    for car in (0, 3, 5):
        for mag in (12.9, 13.0, 13.5, 50.0, 99.9, 150.0, -20.0):
            for scrape in (0, 1, 255):
                for flags in (0, 0x800, 0x7FF, 0xFFFFF7FF):
                    for state in (-1, 2):
                        out.append(make(car, state, 8 + car, 1, mag, scrape, flags, 0x2468ACE0 + car, xf))
    for state in (0, 1, 3, 4, 5):
        for scrape, flags in ((1, 0), (0, 0x800), (0, 0)):
            out.append(make(1, state, 9, 1, 20.0, scrape, flags, 4242, 6))
    for update in (0, 1):
        out.append(make(2, -1, 10, update, 60.0, 1, 0, 1, 7))
    return out
