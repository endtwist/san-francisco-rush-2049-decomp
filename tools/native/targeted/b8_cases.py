#!/usr/bin/env python3
"""tools/native/targeted/b8_cases.py CASES_DIR -- seed calls of lane r1-B8 for the functions the 22 sessions never call.

  in_any_enable_get (0x800DDF28), in_stick_dpad_get (0x800DDEA4)   the four per-port flags, with and without the all-ports query
  car_steer_input (0x800E627C), car_pedal_input (0x800E6460)        stick, trigger and button bindings, dead zone, mirror flags
  profile_track_option_get (0x800B4B00)                              every selector over a three-record handle chain
  ctrl_map_entry_valid (0x800D8078)                                  slot kinds around 19, 23 and 25, cursor entries 0..5
  pad_init (0x800E7710)                                              the lock queue created or not, pads connected or not

None of these runs in a recorded session (car_steer_input and car_pedal_input are inlined into car_controls there), so there is
nothing to replay or perturb. This writes ONE SEED CALL per scenario into CASES_DIR/b8seed/<addr>.dcc: the arguments and the
entry words of the state the function reads (the exit words are not meaningful). The seeds are not cases: run

    tools/native/diffcheck --cases CASES_DIR --ref-tree REFTREE --perturb 24 --state ... FUNCTION      (perturb computes every
    variant on the unconverted port, so its expectations are the port's, and writes them under CASES_DIR/perturbed/)

then delete CASES_DIR/b8seed (the check and the mutation then use the variants only).
"""
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dcc_lib as D  # noqa: E402

KIND_F = 102


class Img:
    """the words of N64 memory a call reads: big-endian bytes, set by address, listed as {physical word address: (entry, exit)}"""

    def __init__(self):
        self.b = {}

    def u8(self, a, v):
        self.b[a & 0x1FFFFFFF] = v & 0xFF

    def u16(self, a, v):
        self.u8(a, v >> 8); self.u8(a + 1, v)

    def u32(self, a, v):
        self.u16(a, v >> 16); self.u16(a + 2, v)

    def f32(self, a, f):
        self.u32(a, struct.unpack('>I', struct.pack('>f', f))[0])

    def words(self):
        out = {}
        for a in sorted({x & ~3 for x in self.b}):
            v = 0
            for i in range(4):
                v = v << 8 | self.b.get(a + i, 0)
            out[a] = (v, v)
        return out


def header(addr, retk, sp=0x8081A600):
    return {'addr': addr, 'seq': 0, 'sp': sp, 'retk': retk, 'sym': b''}


def call(addr, retk, args, img, seq, kinds=None, spare=False):
    # spare: one more integer argument (0) that the function ignores. It is a candidate of the perturbation's +-1 walk, whose
    # first variants then are the seed's own state with only that argument changed: the reference computes the expectation, so the
    # seed's exact values (a stick on a dead-zone bound, say) become cases, which no random change of an entry word would reach.
    args = list(args) + ([0] if spare else [])
    t = header(addr, retk)
    c = D.case(t, [0] * len(args), img.words(), [], seq)
    c['args'] = [((kinds[i] if kinds else D.KIND_I), a & 0xFFFFFFFF) for i, a in enumerate(args)]
    return c


G = ord('g') << 8
RET_I = G | ord('i')
RET_V = G | ord('v')


def flags(base, port, vals):
    out = []
    for i, v in enumerate(vals):
        im = Img()
        for k, x in enumerate(v):
            im.u8(base + k, x)
        out.append(call({0x80149B64: 0x800DDF28, 0x80149B74: 0x800DDEA4}[base], RET_I, [port[i]], im, 1000 + i))
    return out


def port_flag_cases(base):
    return flags(base, [-1, -1, 2, 1, 0], [(1, 1, 1, 1), (1, 1, 1, 0), (0, 1, 1, 1), (1, 0, 1, 0), (1, 1, 0, 0)])


# ---- the player record, the car and the pad state of car_steer_input / car_pedal_input
CAR = 0x8014A250
PLAYER = 0x8014A118
SK = 0x80124498          # steer constants: unk_0, deadzone_low_shift, deadzone_high, change_up, change_down
BRAKE_MIN = 0x801244AC


def pad_scene(im, steer_kind, gas, brake, rev, stick_x, stick_y, buttons, trig_throttle=0, trig_brake=0, mirror=(0, 0, 0), no_brake=0,
              over=0, steer=0.0):
    im.u32(PLAYER, 0x00000000)                    # car index 0, pad 0
    im.u32(PLAYER + 0x18, gas)
    im.u32(PLAYER + 0x1C, brake)
    im.u32(PLAYER + 0x20, steer_kind)
    im.u32(PLAYER + 0x2C, rev)
    im.u8(0x8013FECB, over)
    im.u32(0x8013FED0, buttons)
    im.f32(0x80140620, stick_x)
    im.f32(0x80140624, stick_y)
    im.u8(0x80156CFC, trig_throttle)
    im.u8(0x80156CFD, trig_brake)
    im.f32(SK, -0.12)
    im.f32(SK + 4, 0.12)
    im.f32(SK + 8, 0.12)
    im.f32(SK + 12, 0.03)
    im.f32(SK + 16, -0.03)
    im.f32(BRAKE_MIN, 0.1)
    im.u8(0x80151AD8, mirror[0])
    im.u8(0x80140A04, mirror[1])
    im.u8(0x8013F1D9, mirror[2])
    im.u8(0x8013F2FC, no_brake)
    im.f32(CAR + 0x720, steer)
    im.f32(CAR + 0x728, 0.25)
    im.f32(CAR + 0x72C, 0.5)


def steer_cases():
    out = []
    scenes = [
        dict(steer_kind=25, stick_x=0.5, mirror=(0, 0, 0)),
        dict(steer_kind=25, stick_x=-0.5, mirror=(1, 0, 0)),
        dict(steer_kind=25, stick_x=0.05, mirror=(1, 1, 0)),
        dict(steer_kind=25, stick_x=-0.05, mirror=(1, 1, 1), steer=0.3),
        dict(steer_kind=19, stick_x=0.7, mirror=(0, 1, 0)),
        dict(steer_kind=21, stick_x=-0.8, mirror=(0, 0, 1), steer=-0.4),
        dict(steer_kind=25, stick_x=0.9, over=1),
        dict(steer_kind=25, stick_x=0.0, steer=0.03),       # the change from the last steer lands on the lower step bound
        dict(steer_kind=25, stick_x=0.0, steer=-0.03),      # ... and on the upper one
        dict(steer_kind=25, stick_x=-0.12),                 # the stick on the dead-zone bounds
        dict(steer_kind=25, stick_x=0.12),
    ]
    for i, s in enumerate(scenes):
        im = Img()
        pad_scene(im, gas=0x8000, brake=0x4000, rev=0x2000, buttons=0, stick_y=0.0, **s)
        out.append(call(0x800E627C, RET_V, [CAR, PLAYER], im, 2000 + i, spare=True))
    return out


def pedal_cases():
    out = []
    scenes = [
        dict(gas=19, brake=19, stick_y=0.6, buttons=0),
        dict(gas=25, brake=25, stick_y=-0.6, buttons=0),
        dict(gas=21, brake=21, stick_y=0.0, buttons=0, trig_throttle=200, trig_brake=100),
        dict(gas=22, brake=22, stick_y=0.0, buttons=0, trig_throttle=50, trig_brake=255),
        dict(gas=0x8000, brake=0x4000, stick_y=0.0, buttons=0x8000),
        dict(gas=0x8000, brake=0x4000, stick_y=0.0, buttons=0x4000 | 0x2000, rev=0x2000),
        dict(gas=0x8000, brake=0x4000, stick_y=0.0, buttons=0x6000, no_brake=1),
        dict(gas=19, brake=0x4000, stick_y=-0.05, buttons=0, over=1),
    ]
    for i, s in enumerate(scenes):
        im = Img()
        s = dict(s)
        pad_scene(im, steer_kind=25, rev=s.pop('rev', 0x2000), stick_x=0.0, **s)
        out.append(call(0x800E6460, RET_V, [CAR, PLAYER], im, 3000 + i, spare=True))
    return out


# ---- the profile handle chain of profile_track_option_get
OWNER, OBJ, RES, FIELDS = 0x80146150, 0x801391F8, 0x801392F0, 0x8013A028


def option_cases():
    out = []
    for i, sel in enumerate([21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 20, 32, 0]):
        im = Img()
        im.u32(OWNER, OBJ)
        im.u32(OBJ + 44, RES)
        im.u32(RES, FIELDS)
        for k in range(10):
            im.u8(FIELDS + 80 + k, 0x10 + 3 * k - (8 if k % 3 == 2 else 0))
        out.append(call(0x800B4B00, RET_I, [OWNER, sel, 0], im, 4000 + i))
    return out


# ---- the binding rows of ctrl_map_entry_valid
def ctrl_cases():
    out = []
    rows = [
        [5, 7, 25, 3, 9, 11, 1, 2, 4, 6],      # slot 2 is a stick kind
        [5, 7, 19, 3, 25, 11, 1, 2, 4, 6],     # slot 4 holds a stick kind
        [5, 7, 4, 19, 9, 23, 1, 2, 4, 6],      # slot 5 is the locked kind, slot 3 a stick kind
        [8, 8, 8, 8, 8, 8, 8, 8, 8, 8],
    ]
    for i, (row, cur, car) in enumerate([(0, 2, 0), (0, 4, 0), (1, 4, 0), (1, 2, 1), (2, 3, 0), (2, 5, 1), (3, 0, 0), (3, 1, 0)]):
        im = Img()
        im.u32(PLAYER, row << 16)                  # port = row
        im.u32(PLAYER + 76, row << 16)
        im.u16(0x8014A0F8 + 2 * car, cur)
        for r in range(5):
            for k in range(10):
                im.u8(0x8013C068 + 10 * r + k, rows[min(r, 3) if r != row else row][k])
        for k in range(28):
            im.u8(0x80114060 + k, 1 if k not in (6, 12, 17, 22) else 0)
        out.append(call(0x800D8078, RET_I, [car], im, 5000 + i))
    return out


# ---- pad_init: the queue set-up, the pak lock (created on first use) and osContInit, in the order the function makes them
STACK = 0x8081A5F0


def pad_init_cases():
    out = []
    for i, (created, connected) in enumerate([(0, 1), (1, 1), (0, 0), (1, 0)]):
        im = Img()
        im.u8(0x8011194C, created)
        for p in range(4):
            im.u8(0x80156CF0 + 16 * p, connected)
        kids = [D.kid(0x80006A00, [0x80035458, 0x80150F18, 8])]              # osCreateMesgQueue
        kids.append(D.kid(0x80006E10, [5, 0x80035458, 0x80150F58]))          # osSetEventMesg
        if not created:
            kids.append(D.kid(0x80006A00, [0x801497D0, 0x801527E4, 1]))
            kids.append(D.kid(0x800075E0, [0x801497D0, 0, 0]))
        kids.append(D.kid(0x80007270, [0x801497D0, STACK, 1]))                # osRecvMesg (the lock)
        kids.append(D.kid(0x80009450, [0x80035458, 0x80111950, 0x80149440]))  # osContInit
        kids.append(D.kid(0x800075E0, [0x801497D0, 0, 0]))                    # osSendMesg (the unlock)
        out.append(call(0x800E7710, RET_V, [], im, 6000 + i))
        out[-1]['kids'] = kids
    return out


# ---- the comparisons of the float functions sit on exact values (an angle of +-0.0001, an input equal to a bound) that the
# recorded calls and the +-1 walk of the integer arguments never reach: a float argument is not walked. Each scenario here is a
# copy of a recorded call whose argument `at` is the value +1 (as an integer) and whose float arguments are set to the scenario's,
# written with the integer kind, so the perturbation's +-1 walk makes the exact value (and its neighbours) a variant; the reference
# computes the expectation. Needs the recorded calls of the function (a template) in CASES_DIR.
def f32bits(x):
    return struct.unpack('>I', struct.pack('>f', x))[0]


def template(cases_dir, addr):
    import glob
    for f in sorted(glob.glob(os.path.join(cases_dir, '*', '%08X.dcc' % addr))):
        if os.path.basename(os.path.dirname(f)) in ('perturbed', 'b8seed'):
            continue
        cs = D.read(f)
        # a call that made no callee calls: a variant that makes calls the recording lacks is dropped, so an angle exactly on
        # the bound (no sin/cos call) only survives from a template without them
        cs = [c for c in cs if not c['kids']] or cs
        if cs:
            return cs[0]
    return None


def float_cases(cases_dir):
    out = {}
    angle = {0x80090F44: 1e-4, 0x80090E9C: 1e-4, 0x8009EA68: 1e-4, 0x800B5898: 1e-3, 0x800B5940: 1e-3}
    scen = {}
    for a, b in angle.items():
        scen[a] = [([f32bits(v) + 1], 0) for v in (b, -b)]
    # asin_acos_kernel(x, flag): x = 0, 0.5, 2.3e-10, 1.0 and their negatives, flag 0 and 1
    scen[0x8009C3F8] = [([f32bits(x) + 1, fl], 0) for x in (0.0, 0.5, 2.3e-10, 1.0, -0.5, -2.3e-10) for fl in (0, 1)]
    # map_range_clamped(in1, in2, input, out1, out2)
    mr = []
    for in1, in2, x in ((0.0, 10.0, 0.0), (0.0, 10.0, 10.0), (10.0, 0.0, 0.0), (10.0, 0.0, 10.0), (5.0, 5.0, 5.0), (5.0, 5.0005, 5.0)):
        mr.append(([f32bits(in1), f32bits(in2), f32bits(x) + 1, f32bits(100.0), f32bits(200.0)], 0))
    scen[0x800F92C8] = mr
    # atan2f(y, x), exact zeros and unit values, plus a spare integer argument whose walk makes the seed itself a variant
    scen[0x8008C768] = [([f32bits(y), f32bits(x), 0], 0) for y, x in ((0.0, 0.0), (1.0, 0.0), (-1.0, 0.0), (0.0, -1.0), (-1.0, -1.0), (1.0, -1.0), (0.0, -0.0))]   # none reaches a ROM atanf call
    # blit_slot_crop_set(slot, a1, a2, a3, a4): every bound at 1, so the walk makes each one 0, the edge of the `< 0` default
    scen[0x80094E00] = [([None, 1, 1, 1, 1], 0), ([None, 1, 1, 1, 1], 0)]
    for addr, lst in scen.items():
        t = template(cases_dir, addr)
        if t is None:
            print('%08X: no recorded call to copy, skipped' % addr)
            continue
        cs = []
        for i, (vals, _) in enumerate(lst):
            c = dict(t)
            if addr in angle or addr == 0x8008C768:
                c['kids'] = []          # an angle on the bound takes the path that makes no sin/cos call
            c['seq'] = 7000 + i
            c['args'] = [(D.KIND_I, vals[k] if k < len(vals) and vals[k] is not None else t['args'][k][1]) for k in range(max(len(t['args']), len(vals)))]
            cs.append(c)
        out[addr] = cs
    return out


# ---- race_hud_release: the loop over the players (count s16 at 0x80151AD0) with the table entries 0 and 1 of 0x80154350 non-zero;
# a copy of a recorded call (its callee calls are the same for every count: the node ids are -1, so nothing is freed), with a
# spare integer argument (see call())
def race_hud_cases(cases_dir):
    t = template(cases_dir, 0x800D58CC)
    if t is None:
        print('800D58CC: no recorded call to copy, skipped')
        return {}
    cs = []
    for i, n in enumerate((0, 1, 2, 3)):
        c = dict(t)
        c['seq'] = 8000 + i
        c['args'] = [(D.KIND_I, 0)]
        w = {a: [a, e, x] for a, e, x in t['w']}
        for a, v in ((0x151AD0, n << 16), (0x154350, 7), (0x154354, 9)):
            w[a] = [a, v, v]
        c['w'] = list(w.values())
        cs.append(c)
    return {0x800D58CC: cs}


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    d = os.path.join(sys.argv[1], 'b8seed')
    os.makedirs(d, exist_ok=True)
    table = {
        0x800DDF28: port_flag_cases(0x80149B64),
        0x800DDEA4: port_flag_cases(0x80149B74),
        0x800E627C: steer_cases(),
        0x800E6460: pedal_cases(),
        0x800B4B00: option_cases(),
        0x800D8078: ctrl_cases(),
        0x800E7710: pad_init_cases(),
    }
    table.update(float_cases(sys.argv[1]))
    table.update(race_hud_cases(sys.argv[1]))
    for addr, cases in table.items():
        D.write(os.path.join(d, '%08X.dcc' % addr), cases)
        print('%08X: %d seeds' % (addr, len(cases)))


if __name__ == '__main__':
    main()
