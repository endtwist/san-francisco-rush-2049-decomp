"""Seeds for ai_moving_body_slow_factor (0x800BEE2C): the comparisons of the sessions' calls never reach a body in front of the car (all 64
recorded calls skip every body). Car 0 sits at the origin with the identity as its reckoned orientation, bodies at the given offsets, so
the rotated vector is the offset itself: z at the limits 0, 125 and 225 (-0.5, 0, 124, 125, 126, 224, 225, 226) and x at 14 (13, 14, 15).
Entry only (seed_cases.py); the callee log is one mat3_mul_vec3 per body with its exact answer."""
import r2_b4_lib as L

TEMPLATE = {'addr': 0x800BEE2C, 'sym': b'', 'ret': 'v'}
CAR = 0x8014A250                  # cars[0] / game car record
RECKON_POS = CAR + 0x794
RECKON_UV = CAR + 0x7A0
BODIES_PTR, COUNT = 0x80150F38, 0x80150F80
BLOCK = 0x80300000                # the 832-byte block of the bodies


POS = (5.0, -3.0, 7.0)


PERM = [0.0, 0.0, 1.0, 0.0, 1.0, 0.0, 1.0, 0.0, 0.0]     # swaps x and z: the rotated vector is not the offset

MIX = [0.0, 1.0, 0.0, 0.0, 0.0, 1.0, 1.0, 0.0, 0.0]      # local = (y, z, x) of the offset: every component of the offset matters


def one(offsets, out0=2.0, mat=None):
    mat = mat or L.IDENT
    fp = L.fp_of(24)
    OUT = L.SP + 0x40                 # the float the caller passes
    words = {BODIES_PTR: BLOCK, COUNT: len(offsets) + 1, OUT: L.fb(out0)}
    for i in range(9):
        words[RECKON_UV + 4 * i] = L.fb(mat[i])
    for i in range(3):
        words[RECKON_POS + 4 * i] = L.fb(POS[i])
    kids = []
    for j, off in enumerate(offsets):
        for i in range(3):
            words[BLOCK + 64 * j + 40 + 4 * i] = L.fb(off[i] + POS[i])
        kids.append(L.kid_vec(D_, L.MAT3_MUL_VEC3, fp + 0, fp + 12, RECKON_UV, L.mat3_mul_vec3(list(off), mat)))
    return {'args': [CAR, OUT], 'words': words, 'kids': kids}


D_ = None


def seeds(D):
    global D_
    D_ = D
    L.use_sp(0x800BEE2C)
    out = []
    for z in (-0.5, 0.0, 124.0, 125.0, 126.0, 200.0, 224.0, 225.0, 226.0):
        for x in (0.0, 13.0, 14.0, 15.0, -14.0, -15.0):
            out.append(one([(x, 3.0, z)]))
    for z in (100.0, 130.0, 224.0, 226.0):
        for x in (3.0, 14.0, 15.0, -2.0):
            out.append(one([(x, 9.0, z)], mat=PERM))
    for (x, y, z) in ((100.0, 4.0, 5.0), (130.0, 14.0, 5.0), (150.0, 15.0, -5.0), (-3.0, -9.0, 130.0)):
        out.append(one([(x, y, z)], mat=MIX))
    out.append(one([(0.0, 0.0, 130.0), (0.0, 0.0, 100.0), (0.0, 0.0, 180.0)]))
    out.append(one([(0.0, 0.0, 100.0), (0.0, 0.0, 130.0)], out0=0.5))
    out.append(one([(0.0, 0.0, 200.0), (20.0, 0.0, 10.0), (0.0, 0.0, 210.0)]))
    return out
