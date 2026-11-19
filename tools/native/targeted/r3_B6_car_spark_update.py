"""Seeds for car_spark_update (0x8008B69C), which no recorded session calls (the callers carry file-local copies): the flicker animation of a car
effect slot. Arguments: slot (a CarSlot of a car's table: state s16 +4, scene node s16 +6, car s16 +8), enable flag, effect id, the direction
(three floats) and the update halfword. Covered: update 0 / game state bit 8 / hidden state with the flag clear (hide only), the hidden state
with the flag set (place, state 0, show), the shown states 0..7 with the flag set (place, step, the random jump at 3, the cap) and clear (count
down, 4 or more drops to 3, 0 counts out to -1 and hides twice), the speed below and not below 100 (the scaling call), three cars and two
slots, three directions, and three seed words of the generator. Entry only; the reference records the result (seed_cases.py); the callee log is
declared from the path (node calls, LookInDir, mat3_scale, model_part_set), which the reference checks.
"""
import struct

TEMPLATE = {'addr': 0x8008B69C, 'sym': b'car_spark_update', 'ret': 'v'}

CAR_DATA, CAR_STRIDE = 0x80152818, 952
CARS, CARS_STRIDE = 0x8014A250, 2056
MODELS, XFORMS = 0x8012E700, 0x8015F740
GSTATE, SEED = 0x801174B4, 0x8011735C
TEXFRAMES, TABLE = 0x801427C0, 0x80161368
SHOW, HIDE, SCALE, LOOK, PART = 0x8008B0D8, 0x8008AE8C, 0x8008B32C, 0x8008B4C4, 0x8008B000

F32 = struct.Struct('>f')
U32 = struct.Struct('>I')


def f32(x):
    return F32.unpack(F32.pack(x))[0]


def fb(x):
    return U32.unpack(F32.pack(x))[0]


def seeds(D):
    out = []
    table_vals = [0x1111, 0x2222, 0x3333, 0x4444, 0x5555, 0x6666, 0x7777, 0x8888, 0x9999, 0xAAAA]

    def kfa(addr, args):
        k = D.kid(addr, [], 0)
        k['args'] = [((102, fb(v)) if t == 'f' else (D.KIND_I, v & 0xFFFFFFFF)) for t, v in args]
        return k

    def make(car, slot_k, state, handle, on, eid, d, update, gst, mag, rnd, xf):
        slot = CAR_DATA + car * CAR_STRIDE + 272 + 24 * slot_k
        obj = XFORMS + 48 * xf
        words = {slot + 4: ((state & 0xFFFF) << 16) | (handle & 0xFFFF), slot + 8: car << 16, GSTATE: gst,
                 MODELS + 68 * handle + 8: obj, SEED: rnd, CARS + car * CARS_STRIDE + 1008: fb(mag),
                 CAR_DATA + car * CAR_STRIDE + 164: fb(1.5 + car), CAR_DATA + car * CAR_STRIDE + 168: fb(-2.25), CAR_DATA + car * CAR_STRIDE + 172: fb(40.0 + car)}
        # the u16 texture ids (two per word) and the table
        base = TEXFRAMES + (eid // 2) * 4
        words[base] = ((0xA0A0 + (eid & ~1)) << 16) | (0xB0B0 + (eid & ~1))
        for i in range(0, 10, 2):
            words[TABLE + 2 * i] = (table_vals[i] << 16) | table_vals[i + 1]
        tex = (0xA0A0 + (eid & ~1)) if eid % 2 == 0 else (0xB0B0 + (eid & ~1))
        kids = []
        st = state
        hidden_only = update == 0 or (gst & 8) or (st < 0 and not on)
        if not hidden_only:
            def place():
                kids.append(kfa(LOOK, [('i', obj + 36), ('i', obj)]))
                kids[-1]['chg'] = [((obj + 4 * i) & 0x1FFFFFFF, fb([1.0, 0, 0, 0, 1.0, 0, 0, 0, 1.0][i])) for i in range(9)]
                t = int(mag)                      # (s16) of the float, truncated
                if ((t + 0x8000) & 0xFFFF) - 0x8000 < 100:
                    tt = ((t + 0x8000) & 0xFFFF) - 0x8000
                    kids.append(kfa(SCALE, [('i', obj), ('i', obj), ('f', f32(f32(tt) / f32(100.0)))]))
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
                kids.append(kfa(PART, [('i', tex), ('i', 0), ('i', table_vals[st])]))
            else:
                kids.append(kfa(HIDE, [('i', handle), ('i', 1), ('i', 15)]))
        if hidden_only or st < 0:
            kids.append(kfa(HIDE, [('i', handle), ('i', 1), ('i', 15)]))
        return {'args': [slot, on, eid, ('f', fb(d[0])), ('f', fb(d[1])), ('f', fb(d[2])), update], 'words': words, 'kids': kids}

    xf = 3
    for car, slot_k in ((0, 1), (3, 2), (5, 1)):
        for state in (-1, 0, 1, 2, 3, 4, 5, 7):
            for on in (0, 1):
                for mag in (50.0, 150.0):
                    out.append(make(car, slot_k, state, 7 + slot_k, on, 194 + (car & 1), (0.0, 1.0, -0.5), 1, 0, mag, 0x12345678 + car, xf))
    # the guards: update 0, game state bit 8 (and other bits), hidden with the flag set / clear
    for update in (0, 1, 0x10000, -1):
        for gst in (0, 8, 7, 0x108, 0x100):
            for state in (-1, 2):
                out.append(make(1, 1, state, 9, 1, 194, (0.0, 0.0, 1.0), update, gst, 20.0, 777, 5))
    # speed boundaries of the scaling: 99.9 (99), 100.0, 100.9, -3.5 (-3), a speed whose s16 wraps
    for mag in (99.9, 100.0, 100.99, -3.5, 0.0, 99.0):
        out.append(make(2, 1, -1, 11, 1, 195, (1.0, 0.0, 0.0), 1, 0, mag, 99, 8))
        out.append(make(2, 1, 1, 11, 1, 195, (1.0, 0.0, 0.0), 1, 0, mag, 99, 8))
    # the generator: three seeds, the shown state 2 stepping to 3
    for rnd in (0, 1, 0xFFFFFFFF, 0xDEADBEEF, 12345, 0x7FFFFFFF):
        out.append(make(4, 2, 2, 10, 1, 194, (0.25, 0.5, 0.75), 1, 0, 120.0, rnd, 11))
    return out
