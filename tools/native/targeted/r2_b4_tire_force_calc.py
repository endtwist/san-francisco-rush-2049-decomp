"""Seeds for tire_force_calc (0x800BCBB8): the comparisons the 22 sessions never take at their limits. The templates are recorded calls
(DC_CASES, the first front and the first rear tire call); a seed changes only the suspension compression, the opposite side's compression
and the tire's vertical velocity, so that `suscomp > 0`, `otsuscomp > 0`, `suscomp > 10`, `tirev[1] < 0`, `tirev[1] < 1`, the lower clamp of
the normal force (`normal < 0`) and its upper clamp (`normal > mass`, the car's weight) are taken at their limits and on both sides.
The call log is the template's with the normal force of the tire_friction_circle call recomputed here (single-rounded float32 steps, as the
function computes them); nothing in a seed is an expectation (seed_cases.py: the reference port records the result). Entry only.
"""
import glob
import os
import copy
import r2_b4_lib as L
import dcc_lib as D

TEMPLATE = {'addr': 0x800BCBB8, 'sym': b'', 'ret': 'v'}
MASS, MASS_SCALE, IDT = 1468, 1472, 1592          # Car.mass, mass_scale, idt_638_ (N64 offsets)
C10, C14 = 0x80123E10, 0x80123E14


def templates():
    out = []
    want = {0: False, 2: False}
    for f in sorted(glob.glob(os.path.join(os.environ.get('DC_CASES', ''), '*', '800BCBB8.dcc'))):
        for c in D.read(f):
            m = c['args'][0][1]
            tire = (c['args'][3][1] - (m + 1072)) // 92
            if tire in want and not want[tire] and len(c['kids']) == 2:
                want[tire] = True
                out.append(c)
    return out


def word(c, addr):
    for w in c['w']:
        if (w[0] | 0x80000000) == (addr | 0x80000000):
            return w[1]
    return 0


def fl(c, addr):
    return L.bf(word(c, addr))


def seeds(D_unused):
    out = []
    for t in templates():
        m = t['args'][0][1]
        tirev = t['args'][1][1]
        args = [x[1] for x in t['args']]
        mass, ms, idt = fl(t, m + MASS), fl(t, m + MASS_SCALE), fl(t, m + IDT)
        c10, c14 = fl(t, C10), fl(t, C14)
        sr, ars, cd, rd = (L.bf(args[8]), L.bf(args[9]), L.bf(args[10]), L.bf(args[11]))
        grid = []
        for sus in (0.0, 0.25, 10.0, 10.5, 20.0):
            for ots in (0.0, 0.5):
                for tv1 in (-1.0, 0.0, 0.5, 1.0, 2.0):
                    grid.append((sus, ots, tv1))
        for k, (sus, ots, tv1) in enumerate(grid):
            f32 = L.f32
            arforce = f32(f32(sus - ots) * ars) if (sus > 0.0 and ots > 0.0) else 0.0
            damping = cd if tv1 < 0.0 else rd
            if sus > 10.0:
                if tv1 < 1.0:
                    v1 = f32(f32(f32(f32(f32(1.0 - tv1) * ms) * -0.25) * idt))
                else:
                    v1 = f32(f32(arforce + f32(sus * sr)) - f32(tv1 * damping))
            elif sus > 0.0:
                v1 = f32(f32(arforce + f32(sus * sr)) - f32(tv1 * damping))
            else:
                v1 = 0.0
            v1 = f32(v1 * f32(idt * f32(f32(idt * c10) - c14)))
            normal = v1
            if normal < 0.0:
                normal = 0.0
            elif normal > mass:
                normal = mass
            words = {(w[0] | 0x80000000): w[1] for w in t['w']}
            words[tirev + 4] = L.fb(tv1)
            kids = copy.deepcopy(t['kids'])
            for kd in kids:
                kd['in'] = []
            kids[0]['args'][2] = (L.KF, L.fb(normal))
            a = list(t['args'])
            a[6] = (L.KF, L.fb(sus))
            a[7] = (L.KF, L.fb(ots))
            # the mass is varied too for the clamp: every fifth seed puts the weight at the normal force
            if k % 5 == 3 and normal > 0.0:
                words[m + MASS] = L.fb(normal)
                kids[0]['args'][2] = (L.KF, L.fb(normal))
            out.append({'args': [(('f', x[1]) if x[0] == L.KF else x[1]) for x in a], 'words': words, 'kids': kids})
    return out
