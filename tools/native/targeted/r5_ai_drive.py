"""Seeds for ai_drive (0x800E4B58): the float comparisons and exact-boundary tests that its mutation survivors need and that the 22 sessions never pin (every compared float is
random there). The builder holds a float32 model of the function (struct round trips; the build is -ffp-contract=off) that turns a scenario (along, segment length,
sideways offset, the point and path, the clock and switch time, the route's points, the car's velocity, difficulty, tire flags, gas and brake state) into the entry words and
the callee log, in the order of the function: ai_path_search(1), the path point walkers (next / prev) with their answers, ai_path_search(0), ai_steer_target, atan2f with the exact
float arguments the function computes (its answer is the declared angle), and text_color_set / text_draw for a segment below the limit. Nothing in a seed is an expectation;
the reference records the exit words.
Families (equal values built on purpose):
  * along == segment length (advance), along == 0 and along == -0 (no step back), along == 100 and across == +-100 (the force flag), the look-ahead remainder exactly 0, the
    segment length exactly the debug limit with the remainder below zero, the sideways offset exactly at the two limits (the speed factor), the point index 10 / 11 / 12 with the
    off-path time exactly 1 second, a step below and above,
  * vy exactly 0 and -0 (the reversing factor against the floor), difficulty 2 with a slipping tire 0 and tire 1 (the first-tire branch), difficulty 0, 1, 3 with the same flags,
    the gas exactly -0.75 after the integration (the brake term) with a non-zero brake,
  * the clamps of gas, brake and steering at their limits, the angle declared at 0, -1, pi, above pi, and values between; random scenarios (seeded) over every input.
Entry only: the reference (the unconverted port) records the result (seed_cases.py).

    seed_cases.py --cases C --ref-tree REF --fn 0x800E4B58 --spec r5_ai_drive.py
"""
import math
import random
import struct
import dcc_lib as D

CARS, CS = 0x8014A250, 0x808
REC, RS = 0x80152818, 952
ROUTES = 0x8012E5E8
PB = 0x80288000                   # the points of the route the seeds use (8 bytes each)
DIFF = 0x801543C8                 # the difficulty byte (unk_8015439C + 0x2C)
RACE_CLOCK = 0x801543CC
SPD_MUL, SPD_FLOOR = 0x801161D4, 0x801161E4
GAS, BRAKE, STEER = 0x80153F68, 0x80153F48, 0x80153F28
C = {0x80124454: 0x3FBBBBBC, 0x80124458: 0x3DCCCCCD, 0x8012445C: 0x3E99999A, 0x80124460: 0x3803126F, 0x80124464: 0x3727C5AC, 0x80124468: 0x3F866666,
     0x8012446C: 0x3E3B645A, 0x80124470: 0x42D8DE12, 0x80124474: 0x40490FDB, 0x80124478: 0x3F22F983}
K454, K458, K45C, K460, K464, K468, K46C, K470, K474, K478 = [struct.unpack('>f', struct.pack('>I', C[a]))[0] for a in sorted(C)]
MUL = [0.8, 1.0, 1.25, 1.5]
FLOOR = [60.0, 90.0, 110.0, 130.0]
CALL = dict(ps=0x800E451C, nxt=0x800B9338, prv=0x800DC080, steer=0x800E398C, atan=0x8008C768, tcol=0x800B74A0, tdraw=0x800B71D4)
DEBUG_TEXT = 0x80120E50


def F(x):
    return struct.unpack('>f', struct.pack('>f', x))[0]


def fb(x):
    return struct.unpack('>I', struct.pack('>f', x))[0]


def fsqrt(x):
    return F(math.sqrt(x)) if x >= 0 else float('nan')


def put(w, addr, v, width=4):
    v &= (1 << (8 * width)) - 1
    for i in range(width):
        a = addr + i
        wa = a & ~3
        sh = 24 - 8 * (a & 3)
        cur = w.get(wa, 0)
        w[wa] = (cur & ~(0xFF << sh) & 0xFFFFFFFF) | (((v >> (8 * (width - 1 - i))) & 0xFF) << sh)


def point(k):
    """route point k of the seeds' route: (x, y, z, speed, type), deterministic and varied"""
    r = random.Random(1000 + k)
    return (r.randint(-300, 300), r.randint(-40, 40), r.randint(-300, 300), r.randint(30, 160), r.randint(0, 3))


NPTS = 96


def kfloat(name, bits, args, fret=0):
    k = D.kid(CALL[name], [], 0, [])
    k['args'] = [(102, a) for a in args]
    k['ret'] = (0, 0, fret & 0xFFFFFFFF, 0)
    return k


DEFAULT = dict(slot=0, along=30.0, seg=50.0, across=3.0, point=20, path=0, switch=5.0, clock=6.0, vx=1.0, vy=20.0, vz=-3.0, dif=1, tire0=0, tire1=0, gas=0.25, brake=0.0,
               drone=1.0, dt=0.0166667, ang=1.0, low=0x1234, pathlow=0x00AB, ptmap=None, vy_match=False, gas_for=None)


def nextafter32(x, up):
    b = struct.unpack('>i', struct.pack('>f', x))[0]
    if x == 0:
        return 1.4e-45 if up else -1.4e-45
    b += 1 if (x > 0) == up else -1
    return struct.unpack('>f', struct.pack('>i', b))[0]


def scenario(**kw):
    try:
        return scenario_(**kw)
    except IndexError:
        return None


def scenario_(**kw):
    p = dict(DEFAULT)
    p.update(kw)
    for key in ('along', 'seg', 'across', 'switch', 'clock', 'vx', 'vy', 'vz', 'gas', 'brake', 'drone', 'dt', 'ang'):
        p[key] = F(p[key])
    slot = p['slot']
    car, nav = CARS + CS * slot, REC + RS * slot
    ptmap = p['ptmap'] or point
    path = p['path']
    w = {}
    for a, v in C.items():
        put(w, a, v)
    for k in range(4):
        put(w, SPD_MUL + 4 * k, fb(MUL[k]))
        put(w, SPD_FLOOR + 4 * k, fb(FLOOR[k]))
    put(w, ROUTES + 8 * path, NPTS << 16)
    put(w, ROUTES + 8 * path + 4, PB)
    for k in range(NPTS):
        x, y, z, sp, ty = ptmap(k)
        put(w, PB + 8 * k, x & 0xFFFF, 2)
        put(w, PB + 8 * k + 2, y & 0xFFFF, 2)
        put(w, PB + 8 * k + 4, z & 0xFFFF, 2)
        put(w, PB + 8 * k + 6, sp, 1)
        put(w, PB + 8 * k + 7, ty, 1)
    point_i = p['point']
    along, seg, across = p['along'], p['seg'], p['across']
    put(w, nav + 0x314, fb(along))
    put(w, nav + 0x320, fb(seg))
    put(w, nav + 0x318, fb(across))
    put(w, nav + 0x338, ((point_i & 0xFFFF) << 16) | (p['low'] & 0xFFFF))
    put(w, nav + 0x33C, ((path & 0xFFFF) << 16) | (p['pathlow'] & 0xFFFF))
    put(w, nav + 0x334, fb(p['switch']))
    put(w, RACE_CLOCK, fb(p['clock']))
    put(w, car + 0x7C6, slot, 2)
    vx, vy, vz = p['vx'], p['vy'], p['vz']
    put(w, car + 0x488, p['tire0'], 1)
    put(w, car + 0x4E4, p['tire1'], 1)
    put(w, car + 0x7EC, fb(p['drone']))
    put(w, car + 0x634, fb(p['dt']))
    put(w, DIFF, p['dif'] & 0xFF, 1)
    put(w, GAS + 4 * slot, fb(p['gas']))
    put(w, BRAKE + 4 * slot, fb(p['brake']))
    kids = []
    nxt = lambda i: i + 1
    prv = lambda i: i - 1

    def K(name, *args):
        kids.append(D.kid(CALL[name], list(args), 0, []))

    def Knext(i):
        if i + 1 >= NPTS - 1:
            raise IndexError(i)
        k = D.kid(CALL['nxt'], [i, path], nxt(i), [])
        kids.append(k)
        return nxt(i)

    pnt = point_i
    race_clock, switch = p['clock'], p['switch']
    K('ps', 1, car, nav + 0x314)
    if seg <= along:
        pnt = Knext(pnt)
        switch = race_clock
        K('ps', 0, car, nav + 0x314)
    elif along < 0.0:
        kids.append(D.kid(CALL['prv'], [pnt, path], prv(pnt), []))
        pnt = prv(pnt)
        K('ps', 0, car, nav + 0x314)
    ni = Knext(pnt)
    t = F(along / seg)
    if t < 0.0:
        t = 0.0
    elif 1.0 < t:
        t = 1.0
    f0 = F(F(float(ptmap(pnt)[3])) * K454)
    f1 = F(F(float(ptmap(ni)[3])) * K454)
    nts = F(F(F(f1 - f0) * t) + f0)
    a = across
    a = a if 0.0 < a else -a
    if a < K458:
        g = 1.0
    elif 80.0 < a:
        g = K45C
    else:
        g = F(1.0 - F(F(a * a) * K460))
    nts = F(nts * g)
    if nts < 28.0:
        nts = 28.0
    pp = ptmap(pnt)
    idx = Knext(pnt)
    q = ptmap(idx)
    rem = F(F(along + 80.0) - seg)
    sg = seg
    steps = 0
    while 0.0 < rem:
        steps += 1
        if steps > 40:
            raise IndexError('loop')
        pp = q
        idx = Knext(idx)
        q = ptmap(idx)
        dx, dy, dz = F(float(q[0] - pp[0])), F(float(q[1] - pp[1])), F(float(q[2] - pp[2]))
        sg = fsqrt(F(F(F(dx * dx) + F(dy * dy)) + F(dz * dz)))
        rem = F(rem - sg)
    if sg < K464:
        K('tcol', 5)
        K('tdraw', 0x50, 0xA0, DEBUG_TEXT)
        wv = 1.0
    else:
        wv = F(F(sg + rem) / sg)
    if wv < 0.0:
        wv = 0.0
    elif 1.0 < wv:
        wv = 1.0
    tg = [F(F(F(float(q[j] - pp[j])) * wv) + float(pp[j])) for j in range(3)]
    K('steer', slot)
    # the throttle law
    s = nts
    if p['vy_match']:
        vy = 1.0          # any non-negative value: only its sign decides the factor; the exact value is set below
    if vy < 0.0:
        s = F(s * MUL[p['dif']])
    else:
        fl = FLOOR[p['dif']]
        if s < fl:
            s = fl
    s = F(s * p['drone'])
    if p['vy_match']:
        want = F(s * K468)
        vy = want
        vx = vz = 0.0
        for cand in (want, nextafter32(want, True), nextafter32(want, False)):
            if fsqrt(F(F(F(vx * vx) + F(cand * cand)) + F(vz * vz))) == want:
                vy = cand
                break
        else:
            return None
    put(w, car + 0x220, fb(vx))
    put(w, car + 0x224, fb(vy))
    put(w, car + 0x228, fb(vz))
    if p['dif'] < 2 and (p['tire0'] == 40 or p['tire1'] == 40):
        pass
    elif p['gas_for'] is not None:
        # gas such that gas + e * gain == the wanted value exactly (e computed here)
        want = F(s * K468)
        have = fsqrt(F(F(F(vx * vx) + F(vy * vy)) + F(vz * vz)))
        e = F(want - have)
        if want < have:
            e = F(e * 0.5)
        add = F(e * K46C)
        target = p['gas_for']
        found = None
        base = F(target - add)
        cand = base
        for _ in range(8):
            if F(cand + add) == target:
                found = cand
                break
            cand = nextafter32(cand, True)
        if found is None:
            cand = base
            for _ in range(8):
                if F(cand + add) == target:
                    found = cand
                    break
                cand = nextafter32(cand, False)
        if found is None:
            return None
        put(w, GAS + 4 * slot, fb(found))
    # the steering: target[0] scaled, atan2f(target[2], target[0])
    tg0 = F(tg[0] * F(p['dt'] * K470))
    kids.append(kfloat('atan', 0, [fb(tg[2]), fb(tg0)], fb(p['ang'])))
    return {'args': [car], 'words': w, 'kids': kids}


def seeds(D_):
    out = []

    def add(**kw):
        s = scenario(**kw)
        if s is not None:
            out.append(s)

    # exact boundaries
    for seg_along in ((60.0, 60.0), (60.0, 59.99999), (60.0, 60.00001), (60.0, 0.0), (60.0, -0.0), (60.0, -0.001), (150.0, 100.0), (150.0, 100.00001), (150.0, 99.99999),
                      (100.0, 20.0), (100.0, 20.00001), (100.0, 19.99999), (K464, -100.0), (K464, -80.0), (K464 * 2, -100.0), (40.0, -40.0)):
        for point_i in (3, 10, 11, 12):
            add(seg=seg_along[0], along=seg_along[1], point=point_i)
    for across in (K458, -K458, nextafter32(K458, True), nextafter32(K458, False), 80.0, -80.0, nextafter32(80.0, True), nextafter32(80.0, False), 100.0, -100.0,
                   nextafter32(100.0, True), nextafter32(100.0, False), 0.0, -0.0, 79.0, 1.0):
        for along in (0.0, 30.0, 100.0):
            add(across=across, along=along, seg=150.0 if along == 100.0 else 90.0)
    for dclock in (1.0, 0.99999, 1.00001, 0.5, 2.0):
        for point_i in (10, 11, 12, 30):
            add(clock=10.0 + dclock, switch=10.0, point=point_i)
    for vy in (0.0, -0.0, 1e-30, -1e-30, 5.0, -5.0):
        for dif in (0, 1, 2, 3):
            for drone in (1.0, 0.7):
                add(vy=vy, dif=dif, drone=drone, vx=0.0, vz=0.0)
                add(vy=vy, dif=dif, drone=drone, vx=3.0, vz=-4.0, along=10.0, seg=30.0)
    for dif in (0, 1, 2, 3):
        for t0, t1 in ((40, 0), (0, 40), (40, 40), (39, 41), (0, 0)):
            for vy in (20.0, -3.0):
                add(dif=dif, tire0=t0, tire1=t1, vy=vy, gas=0.7, brake=0.6)
    # the integration lands exactly on -0.75 (and a step either side), with a brake to keep
    for dif in (0, 1, 2, 3):
        for gf in (-0.75, nextafter32(-0.75, True), nextafter32(-0.75, False), 0.0, 1.0, -1.0, 1.5, -0.0, 0.5):
            for brake in (0.5, 0.0, -0.3, 1.5):
                add(dif=dif, vy_match=True, gas_for=gf, brake=brake, drone=1.0)
                add(dif=dif, vy_match=True, gas_for=gf, brake=brake, drone=0.8, along=15.0, seg=44.0)
    n_ang = 0
    # gas, brake and the steering clamps: the gas state and velocity so that the integrated gas is below 0, above 1; the brake above 1; the angle values
    for gas, brake, vy, ang in itertools_product((-2.0, -0.9, -0.76, -0.75, -0.74, 0.0, 0.5, 1.0, 1.5, 3.0), (0.0, 0.9, 1.0, 1.5, -0.2), (0.0, 2.0, 200.0), (0.0, -0.0, -1.0, 1.0, math.pi, 3.5, 7.0, 0.7)):
        n_ang += 1          # the declared angle is not part of a case's identity: the nav point's low half keeps the cases apart
        add(gas=gas, brake=brake, vy=vy, ang=F(ang), vx=0.0, vz=0.0, low=n_ang)
    # random scenarios over every input
    rnd = random.Random(20261121)
    for n in range(500):
        add(slot=rnd.choice((0, 1, 2, 3, 4, 5)), along=F(rnd.uniform(-120, 200)), seg=F(rnd.uniform(5, 200)), across=F(rnd.uniform(-150, 150)), point=rnd.randint(2, 50),
            path=rnd.choice((0, 1, 2, 3)), switch=F(rnd.uniform(0, 10)), clock=F(rnd.uniform(0, 14)), vx=F(rnd.uniform(-60, 60)), vy=F(rnd.uniform(-30, 80)),
            vz=F(rnd.uniform(-60, 60)), dif=rnd.randint(0, 3), tire0=rnd.choice((0, 0, 40)), tire1=rnd.choice((0, 0, 40)), gas=F(rnd.uniform(-1.5, 1.5)),
            brake=F(rnd.uniform(-0.5, 1.5)), drone=F(rnd.uniform(0.5, 1.2)), dt=F(rnd.uniform(0.008, 0.05)), ang=F(rnd.uniform(-1, 4.5)), low=rnd.randint(0, 0xFFFF))
    return out


def itertools_product(*a):
    import itertools
    return itertools.product(*a)
