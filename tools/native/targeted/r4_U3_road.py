"""Seeds for road (0x800CF06C, phase A of the car physics): the 22 sessions drive on flat road, so the suspension compression (tire compression minus the road
height) is never at a limit. Stated here: the road height wheel_force returns (the declared kid's changed words) against the tire compression words so that the
compression lands exactly on 0, -0 and +-3 and a step either side of each, and the air velocity (the height change times 1/dt) exactly at +-40 and a step either
side, for the four wheels of one call at a time. Entry only: the car's words, the frame words wheel_force fills (the road point), the callee log declared.
The reference records the result.
"""
import glob
import os
import struct
import r2_b4_lib as L
import dcc_lib as D

TEMPLATE = {'addr': 0x800CF06C, 'sym': b'road', 'ret': 'v'}
ADDR = 0x800CF06C
CARS = 0x8014A250
STRIDE = 0x808
PRE, FORCE, TAIL = 0x800C6404, 0x800C6AA0, 0x800CED3C
f32 = L.f32
fb = L.fb


def sp():
    for f in sorted(glob.glob(os.path.join(os.environ.get('DC_CASES', ''), '*', '%08X.dcc' % ADDR))):
        if '/perturbed/' in f or '/targeted/' in f:
            continue
        r = D.read(f)
        if r:
            return r[0]['sp']
    return 0x8081A000


def nextf(x, up):
    b = struct.unpack('<i', struct.pack('<f', x))[0]
    if x == 0.0:
        return 1.4e-45 if up else -1.4e-45
    b += 1 if (x > 0) == up else -1
    return struct.unpack('<f', struct.pack('<i', b))[0]


def seeds(D):
    out = []
    SP = sp()
    F = (SP - 0xC0) & ~7
    OUT = F + 0xA8
    comp = [0.0, -0.0, nextf(0.0, True), nextf(0.0, False), 3.0, nextf(3.0, True), nextf(3.0, False), -3.0, nextf(-3.0, True), nextf(-3.0, False),
            10.0, -10.0, 100.0]
    gaps = [0.0, 40.0, nextf(40.0, True), nextf(40.0, False), -40.0, nextf(-40.0, True), nextf(-40.0, False), 1.0e30, -1.0e30, 0.5]
    idts = [1.0, 2.0, 0.0]
    combos = [(c, g, t) for c in comp for g in gaps for t in idts]
    for slot in (0, 4):
        car = CARS + slot * STRIDE
        for j in range(0, len(combos), 3):
            words = {}
            kids = [D.kid(PRE, [car], 0, [])]
            for i in range(4):
                c, g, t = combos[(j + i * 7) % len(combos)]
                # tire compression tp[i] - road_y = c with the road height 0: tp = c; the stored height is -c, the air velocity (-c - last) * idt = g
                last = f32(-c - g) if g not in (1.0e30, -1.0e30) else (-c - g)
                words[car + 0x5DC + 4 * i] = fb(c)
                words[car + 0x5EC + 4 * i] = fb(last)
                words[car + 0x638] = fb(t)
                kids.append(D.kid(FORCE, [car, car + 0x244 + 12 * i, OUT, car + 0x60C + 4 * i, car + 0x310 + 0x24 * i, i], 0,
                                  [(OUT, 0), (OUT + 4, 0), (OUT + 8, 0)]))
            kids.append(D.kid(TAIL, [car], 0, []))
            out.append({'args': [car], 'words': words, 'kids': kids})
    return out
