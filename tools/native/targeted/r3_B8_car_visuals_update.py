"""Seeds for car_visuals_update (0x800924F4): the 22 sessions only call it with op 1 on a hidden trail (car_vis_flag_clear and scene_node_hide).
Every other path is stated here: op 0, the show path, the sound start (with and without a sound already playing), the growth and shrink steps
with their end-of-step tests, the pose / crash-effect path of a shown trail, the visibility and translucency flags. Entry only (made up from
the C, no ROM data): a seed gives the slot record, the car's model and game records and the globals the function reads, and declares the
callee log the path must make (a Python mirror of the control flow, `trace`); the reference port records the result (seed_cases.py), and a
seed whose callee calls differ from the declared log is dropped, so a mirror error shows as fewer seeds recorded.
"""
import glob
import os
import random
import struct
import r2_b4_lib as L
import dcc_lib as D

TEMPLATE = {'addr': 0x800924F4, 'sym': b'car_visuals_update', 'ret': 'v'}
ADDR = 0x800924F4

CARS = 0x8014A250          # model records, 2056 bytes
GAME_CAR = 0x80152818      # 952 bytes
SLOTS = 0x80152928         # car slot tables: GAME_CAR + 272
MODELS = 0x8012E700        # scene nodes, 68 bytes
CAR_TYPES = 0x8011B4B4     # 12 bytes per type
PLAYERS = 0x8014A118
RACE_OVER = 0x8013FECB     # s8
LUCENT = 0x80140418        # s8 (unk_801403DC.unk_3C)
CLOCK = 0x801543CC
K0, K1, K2, K3 = 0x801239F0, 0x801239F4, 0x801239F8, 0x801239FC
HUMANS = 0x8014A108        # s16
LOCK = 0x80142728
IDENT = 0x8011418C

HIDE, SHOW, FLAG_CLEAR = 0x8008AE8C, 0x8008B0D8, 0x80092484
SND_PLAY, SND_PARAMS, SND_VOLUME, SND_FREE = 0x80092360, 0x80091CA4, 0x80091E5C, 0x80091C04
RECV, SEND = 0x80007270, 0x800075E0
POSE, MAT3_COPY, ROT_X, CRASH = 0x8008D6FC, 0x8008D6B0, 0x80090F44, 0x8008EA10
VSHOW, VPART = 0x8008B26C, 0x8008D8D8

HANDLE = 0x1F0
NEW_SOUND = 77
OLD_SOUND = 41


def sp():
    for f in sorted(glob.glob(os.path.join(os.environ.get('DC_CASES', ''), '*', '%08X.dcc' % ADDR))):
        if '/perturbed/' in f or '/targeted/' in f:
            continue
        r = D.read(f)
        if r:
            return r[0]['sp']
    return 0x8081A000


def fb(x):
    return L.fb(x)


def f32(x):
    return L.f32(x)


def kid(addr, args, ret=0):
    k = L.kid_args(D, addr, args)
    k['ret'] = (ret & 0xFFFFFFFF, 0, 0, 0)
    return k


def trace(p, fp_pos, fp_mat, v):
    """the callee log of the function for the parameters p"""
    kids = []
    flags = p['flags']
    state = p['state']
    msound = p['sound']
    clock = p['clock']
    time = p['time']
    mstate = p['mstate']
    ro = p['ro']
    slot = p['slot']
    handle = HANDLE

    def sound_start():
        nonlocal msound
        kids.extend([kid(SND_PLAY, [('i', 61), ('i', p['player']), ('i', 2), ('i', 2)], NEW_SOUND),
                     kid(RECV, [('i', LOCK), ('i', 0), ('i', 1)]),
                     kid(SND_PARAMS, [('i', NEW_SOUND), ('f', -2.0), ('f', -2.0), ('f', -2.0), ('f', 0.75)]),
                     kid(SEND, [('i', LOCK), ('i', 0), ('i', 0)]),
                     kid(SND_VOLUME, [('i', NEW_SOUND), ('f', 0.5)])])
        msound = NEW_SOUND

    def sound_free():
        nonlocal msound
        if msound != 0xFFFFFFFF:
            kids.append(kid(SND_FREE, [('i', msound)]))
            msound = 0xFFFFFFFF

    if p['op'] == 0:
        if p['handle'] >= 0:
            kids.append(kid(HIDE, [('i', p['handle']), ('i', 0), ('i', 15)]))
        return kids
    reverse = flags & 1
    if mstate == 0 or ro != 0:
        if flags & 16:
            flags &= ~256
            flags |= 4608
            if msound == 0xFFFFFFFF:
                sound_start()
        elif not (flags & 4096):
            kids.append(kid(FLAG_CLEAR, [('i', slot), ('i', reverse)]))
            kids.append(kid(HIDE, [('i', handle), ('i', 0), ('i', 15)]))
            return kids
    if mstate != 0 and not (flags & 16):
        kids.append(kid(SHOW, [('i', handle), ('i', 0), ('i', 15)]))
        flags |= 4368
        state = 0
        time = f32(clock + p['k0'])
        if msound == 0xFFFFFFFF:
            sound_start()
    if flags & 4096:
        growing = (flags & 256) != 0
        if not growing and (flags & 512) and mstate != 0 and ro == 0:
            flags &= ~512
            flags |= 256
            growing = True
        if growing:
            if time < clock:
                kids.append(kid(POSE, [('i', handle), ('i', fp_pos), ('i', 0)]))
                state += 1
                time = f32(clock + p['k1'])
                if state == 6:
                    flags &= ~4352
                    sound_free()
        elif flags & 512:
            if time < clock:
                kids.append(kid(POSE, [('i', handle), ('i', fp_pos), ('i', 0)]))
                state -= 1
                time = f32(clock + p['k2'])
                if state == -1:
                    flags &= ~4624
                    sound_free()
    if flags & 16:
        kids.append(kid(MAT3_COPY, [('i', IDENT), ('i', fp_mat)]))
        kids.append(kid(ROT_X, [('f', f32(f32(p['angle']) * f32(p['k3']))), ('i', fp_mat)]))
        kids.append(kid(POSE, [('i', handle), ('i', 0), ('i', fp_mat)]))
        if p['humans'] == 1:
            kids.append(kid(CRASH, [('i', slot), ('i', 7 if reverse else 6), ('i', 0), ('i', fp_pos)]))
    hulk = (p['car_flags'] & 16) != 0
    vs = p['vs']
    kids.append(kid(VSHOW, [('i', 0 if (hulk or p['hidden'] != 0) else 1), ('i', v)], vs))
    if vs:
        kids.append(kid(VPART, [('i', v), ('i', 1 if p['quality'] >= 2 else 0), ('i', p['part'])]))
    return kids


def seed(p):
    slot = p['slot']
    k = p['k']
    v = GAME_CAR + 952 * slot + 272 + 24 * k
    car = CARS + 2056 * slot
    gc = GAME_CAR + 952 * slot
    pl = PLAYERS + 76 * (slot % 4)      # the four player records (cars 4 and 5 share them: a record past the table would lie over the cars)
    w = {}

    def half(addr, hi, lo):
        w[addr] = ((hi & 0xFFFF) << 16) | (lo & 0xFFFF)

    half(v + 4, p['state'], p['handle'])
    half(v + 8, slot, 0)
    w[v + 12] = p['flags']
    w[v + 16] = fb(p['time'])
    w[v + 20] = 0x800924F4
    w[car + 8] = p['type'] << 24
    half(car + 1016, p['mstate'], 0)
    w[car + 1020] = p['sound']
    half(car + 1988, 0, p['player'])
    w[CAR_TYPES + 12 * p['type']] = fb(p['t0'])
    w[CAR_TYPES + 12 * p['type'] + 4] = fb(p['t1'])
    w[RACE_OVER & ~3] = p['ro'] & 0xFF
    w[LUCENT & ~3] = (p['lucent'] & 0xFF) << 24
    w[CLOCK] = fb(p['clock'])
    w[K0], w[K1], w[K2], w[K3] = fb(p['k0']), fb(p['k1']), fb(p['k2']), fb(p['k3'])
    half(HUMANS, p['humans'], 0)
    w[gc + 232] = p['car_flags']
    w[gc + 860] = ((p['part'] & 0xFF) << 24) | ((p['quality'] & 0xFF) << 16) | (p['hidden'] & 0xFF)
    w[gc + 896] = pl
    w[pl + 20] = fb(p['angle'])
    w[MODELS + 68 * HANDLE] = p['node_flags']
    fp = (sp() - 48) & ~7
    kids = trace(p, fp, fp + 12, v)
    return {'args': [v, p['op']], 'words': w, 'kids': kids}


def base(**kw):
    p = dict(op=1, slot=0, k=16, state=0, handle=HANDLE, flags=0, time=1.0, type=0, mstate=0, sound=0xFFFFFFFF, player=0, t0=0.5, t1=0.75,
             ro=0, lucent=0, clock=10.0, k0=0.25, k1=0.5, k2=0.125, k3=2.0, humans=2, car_flags=0, part=3, quality=1, hidden=0, angle=0.5,
             node_flags=0x00000011, vs=1)
    p.update(kw)
    return p


def seeds(_):
    out = []
    rnd = random.Random(2049)
    # op 0: hide with and without a scene object
    for h in (HANDLE, -1, 0):
        for op in (0, 1):
            if op == 1:
                continue
            out.append(seed(base(op=0, handle=h)))
    # structured: the bit combinations of the flags the function tests, the model state, race over, the sound, the timer
    for flags in range(0, 32):
        fl = ((flags & 1) * 1) | (((flags >> 1) & 1) * 16) | (((flags >> 2) & 1) * 256) | (((flags >> 3) & 1) * 512) | (((flags >> 4) & 1) * 4096)
        for mstate in (0, 3):
            for ro in (0, 1):
                for sound in (0xFFFFFFFF, OLD_SOUND):
                    for tm in (5.0, 10.0, 12.0):
                        state = {5.0: 3, 10.0: 5, 12.0: 0}[tm]
                        out.append(seed(base(flags=fl, mstate=mstate, ro=ro, sound=sound, time=tm, state=state, humans=1 + (fl & 1))))
    # the end of the steps: growth reaches 6, shrink reaches -1, with and without a sound
    for fl in (4096 | 256, 4096 | 512, 4096 | 256 | 16, 4096 | 512 | 16 | 1):
        for state in (0, 4, 5, 6, -1, -2):
            for mstate in (0, 2):
                for sound in (0xFFFFFFFF, OLD_SOUND):
                    out.append(seed(base(flags=fl, state=state, mstate=mstate, sound=sound, time=1.0, clock=10.0)))
    # visibility / translucency and the second trail slot, other cars and car types
    for slot in (0, 1, 5):
        for k in (16, 17, 20):
            for car_flags in (0, 8, 16, 24):
                for hidden in (0, 1):
                    for lucent in (0, 1):
                        for vs in (0, 1):
                            for quality in (0, 1, 2, 3):
                                out.append(seed(base(slot=slot, k=k, car_flags=car_flags, hidden=hidden, lucent=lucent, vs=vs, quality=quality,
                                                     flags=4096 | 16 | (k & 1), mstate=2, type=slot * 2, part=slot + 1, player=slot)))
    # random mixtures
    for _ in range(600):
        fl = rnd.choice([0, 1]) | rnd.choice([0, 16]) | rnd.choice([0, 256]) | rnd.choice([0, 512]) | rnd.choice([0, 4096]) | rnd.choice([0, 0x40, 0x2000])
        out.append(seed(base(slot=rnd.randrange(6), k=rnd.choice([16, 17, 18]), flags=fl, state=rnd.randrange(-2, 8), mstate=rnd.choice([0, 1, -1, 400]),
                             ro=rnd.choice([0, 0, 1, 255]), sound=rnd.choice([0xFFFFFFFF, OLD_SOUND]), time=rnd.choice([1.0, 9.99, 10.0, 11.0]),
                             clock=10.0, humans=rnd.choice([0, 1, 1, 2]), car_flags=rnd.choice([0, 8, 16, 24, 0x80]),
                             hidden=rnd.choice([0, 1]), lucent=rnd.choice([0, 1]), vs=rnd.choice([0, 1]), quality=rnd.randrange(0, 4),
                             type=rnd.randrange(13), part=rnd.randrange(0, 5), angle=rnd.choice([0.5, -1.25, 3.0]),
                             k0=rnd.choice([0.25, 1.5]), k1=rnd.choice([0.5, 0.0625]), k2=rnd.choice([0.125, 0.75]), k3=rnd.choice([2.0, -0.5]))))
    return out
