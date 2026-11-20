"""Seeds for setcamview (0x800EB028): the sessions run only a few of the camera modes. Every mode (the byte at +0x35D of the view's car: 0 to 10,
and two values outside the table), the cars with a respawn flag set or clear (the ray test after the orbit camera), the force clamps of the chase
camera, and the vector state of mode 1 are targeted. The camera functions are direct callees (the reference runs them for real: they read the words
given here); View3Cam, the ray test and the thread stop and start are registry calls with a declared answer (the ray test pulls the eye to (1.5, 2.5, 3.5)).
The profile chain of the steady-move camera is absent (the car's player has no handle), so its phase 2 takes the default view."""
import os
import r3_b4_lib as L
import r2_b4_lib as R

TEMPLATE = {'addr': 0x800EB028, 'sym': b'setcamview', 'ret': 'v'}
VIEW3CAM = 0x800EA3F4
POS_PULL = 0x800C69C0
OS_STOP = 0x8000BD90
OS_START = 0x80007080
THREAD = 0x80034840


def base_words(w, p, q, slot, mode, respawn, vel, k, variant):
    """the car game_car[p] (view slot, physics record cars[q]) and the globals the camera functions read"""
    sgn = -1.0 if variant & 1 else 1.0
    mat = L.IDENT if variant & 2 == 0 else L.TILT
    uvs = [0.5, 0.0, 0.0, 0.0, 0.75, 0.0, 0.0, 0.0, 1.0]
    c = L.car_record(w, p, (12.0, 3.0 + variant, -40.0), mat, uvs, vel=vel, va4=(1.0, 2.0, 3.0), node=0, mode=mode, slot=slot, pl_car=q)
    L.put8(w, c + 0x35E, 2)
    w[0x8012E700 + 8] = 0x8015F740                                  # scene node 0 (the car's), whose transform is the first of the pool
    for i in range(12):
        L.putf(w, 0x8015F740 + 4 * i, 0.25 * i)
    cr = L.CARS0 + 2056 * q
    L.put16(w, cr + 0x6C4, respawn)
    # peak forces (x, z lanes of the body and centre vectors): beyond the clamp limits on both sides
    f = [(3000.0, -3000.0), (-3000.0, 3000.0), (100.0, -100.0), (50.0, -50.0)][k % 4]
    for j, off in enumerate((0x148, 0x154, 0x160, 0x16C)):
        L.putf(w, cr + off, f[0] * (1 if j % 2 == 0 else -1) * sgn)
        L.putf(w, cr + off + 8, f[1] * (1 if j % 2 == 0 else -1) * sgn)
    L.putf(w, cr + 0x75C, 0.25 + 0.5 * (k % 3))
    L.putf(w, cr + 0x760, 0.5 + 0.25 * (k % 2))
    L.putf(w, 0x80124518, 0.25)                                     # rest length of the suspension
    v = L.VIEWS0 + 152 * slot
    L.putfv(w, v + 0x84, (4.0, 5.0, 6.0))
    L.putf(w, v + 0x90, 0.5 + k)
    L.putfv(w, v + 0x60, (0.0, 0.0, 1.0, 0.0, 1.0, 0.0, -1.0, 0.0, 0.0))
    L.putfv(w, 0x801526A8 + 12 * slot, (1.5 * sgn, -2.0, 3.0))
    L.putf(w, 0x80110688, 1.0 + k)
    L.putf(w, 0x8011068C, 2.0)
    L.putf(w, 0x80110690, 3.0)
    L.putf(w, 0x80110694, -4.0 * sgn)
    L.putf(w, 0x80110698, 5.0)
    L.putf(w, 0x8011069C, 0.25 + 0.25 * (k % 3))
    L.putf(w, 0x801106A0, 0.5)
    L.putf(w, 0x80124548, 0.001)
    L.putf(w, 0x8012454C, -2000.0)
    L.putf(w, 0x80124550, 2000.0)
    L.putf(w, 0x80124554, 0.5)
    L.put8(w, 0x801613AB, 0 if variant & 4 == 0 else 3)
    L.putf(w, 0x801106C0 + 12, 0.5)
    L.putf(w, 0x801526F8 + 4 * slot, 30.0)                           # ab, AB of the rear camera
    L.putf(w, 0x801526E0 + 4 * slot, 16.0)
    L.putf(w, 0x80152720 + 4 * slot, 0.8)                            # rear-view blend
    L.putf(w, 0x801543CC, 12.5)                                      # race clock
    w[0x8002EB98] = 3 + (k % 3)
    L.put8(w, 0x80110680 + q, k % 3)                                 # finished[q].controller
    L.putf(w, 0x80110668 + 4 * q, 1.0)
    w[0x8012E638 + 12 * slot] = L.fb(2.0)                            # fixed camera
    L.putf(w, 0x8012E63C + 12 * slot, 3.0)
    L.putf(w, 0x8012E640 + 12 * slot, 4.0)
    L.put8(w, 0x8012E670 + slot, k % 2)
    L.putf(w, 0x801244D4, 0.5)
    return c


def seeds(D):
    R.use_sp(0x800EB028)
    local = R.fp_of(0x60) + 0x4C
    out = []
    n = 0
    for mode in list(range(0, 11)) + [11, 255]:
        if os.environ.get('MODES') and str(mode) not in os.environ['MODES'].split(','):
            continue
        for variant in range(8):
            for respawn in (0, -1):
                if respawn and mode not in (2, 3, 4, 8, 10):
                    continue
                n += 1
                w = {}
                p, q, slot = (1, 1, 2) if n % 2 else (3, 2, 1)
                vel = (30.0 * (1 if n % 3 else 0), 1.0, 40.0 * (1 if n % 3 else 0)) if variant % 3 else (3.0, 0.0, -4.0)
                e = base_words(w, p, q, slot, mode, respawn, vel, n, variant)
                cam = L.VIEWS0 + 152 * slot
                if mode == 1 and variant >= 4:
                    L.putf(w, 0x80110694, -60.0)        # the chase camera's vertical offset below the smoothed velocity: the eye is lowered (y < 0)
                kids = []
                if mode == 1:
                    kids = [D.kid(OS_STOP, [THREAD]), D.kid(OS_START, [THREAD])]
                elif mode in (2, 3):
                    kids = [D.kid(VIEW3CAM, [e, cam + 0x24], 0,
                                  [(cam + 0x84 + 4 * i, L.fb(7.0 + i)) for i in range(3)] + [(cam + 0x60 + 4 * i, L.fb(L.IDENT[i])) for i in range(9)])]
                    if respawn:
                        kids.append(D.kid(POS_PULL, [cam + 0x24, local], 0, [(cam + 0x24 + 4 * i, L.fb(1.5 + i)) for i in range(3)]))
                elif mode == 5:
                    kids = [D.kid(0x800E9E2C, [e, cam + 0x24, e + 0x50], 0, [(cam + 0x84 + 4 * i, L.fb(7.0 + i)) for i in range(3)])]
                elif mode == 10:
                    kids = [D.kid(POS_PULL, [cam + 0x24, local], 0, [(cam + 0x24 + 4 * i, L.fb(1.5 + i)) for i in range(3)])]
                elif mode == 4:
                    kids = [D.kid(POS_PULL, [cam + 0x24, e + 8], 0, [(cam + 0x24 + 4 * i, L.fb(1.5 + i)) for i in range(3)])]
                if mode == 7:
                    L.put16(w, 0x8012E6C8 + 2 * slot, variant % 3)
                    L.putf(w, 0x8012E6E8 + 4 * slot, 0.25 * (variant % 4))
                    for i, x in enumerate((1.0, 2.0, 3.0, 4.0, 5.0)):
                        L.putf(w, 0x801108C8 + 4 * i, x)
                    L.putfv(w, 0x8012E690 + 12 * slot, (2.0, 3.0, 4.0))
                    L.putf(w, 0x80143FF4 if False else 0x801543D0, 0.0)
                if mode == 9:
                    ROUTES, PTS = 0x8012E5E8, 0x80420000
                    track = variant % 2 * 2
                    w[e + 0x33C] = track << 16
                    L.put16(w, 0x801391E8 + 2 * slot, 0)
                    L.put16(w, 0x80138878 + 2 * slot, track)
                    L.putf(w, 0x801392B8 + 4 * slot, 0.0)
                    L.putf(w, 0x80139308 + 4 * slot, 0.0)
                    w[ROUTES + 8 * track] = 5 << 16
                    w[ROUTES + 8 * track + 4] = PTS
                    for i, pt in enumerate([(0, 0, 0), (100, 0, 0), (100, 50, 100), (-300, 20, 400), (7, 8, 9)]):
                        w[PTS + 8 * i] = ((pt[0] & 0xFFFF) << 16) | (pt[1] & 0xFFFF)
                        w[PTS + 8 * i + 4] = (pt[2] & 0xFFFF) << 16
                    w[0x80151CE8] = 1
                    w[0x80151CF4 + 80 + 0x24] = (2 << 16)
                    w[0x80151CF4 + 80 + 0x26] = (1 << 16) | 3
                    w[0x80151CF4 + 80 + 0x2A] = (1 << 16)
                    L.put16(w, e + 0xF8, 100 * variant)
                out.append({'args': [e], 'words': w, 'kids': kids})
    return out
