"""Helpers of the round 2 batch B4 seed specs (tools/native/targeted/r2_b4_*.py): float words, the frame of a registry port, and the
callee log entries of the small math callees (mat3_mul_vec3, vec3_mul_mat3, mat3_copy). Entry only: the author states what a call reads and
the callees' declared answers; the reference port records the result (seed_cases.py).

The answers of a math callee are computed here for the operands the seed gives (single-rounded float32 sums of float32 products). The seeds
use operands whose products and sums are exact in float32 (small integers, identity or integer matrices), so the answer does not depend on
whether a compiler fuses the multiply-add.
"""
import struct
from fractions import Fraction

MAT3_MUL_VEC3 = 0x800A61B0
VEC3_MUL_MAT3 = 0x8009E820

import glob
import os
import dcc_lib


def entry_sp(addr, default=0x8081A000):
    """the entry shadow-stack pointer seed_cases.py gives a seed: that of the first recorded call of the function (its template),
    else the TEMPLATE default"""
    for f in sorted(glob.glob(os.path.join(os.environ.get('DC_CASES', ''), '*', '%08X.dcc' % addr))):
        r = dcc_lib.read(f)
        if r:
            return r[0]['sp']
    return default


SP = 0x8081A000             # overwritten by use_sp()


def use_sp(addr):
    global SP
    SP = entry_sp(addr)
    return SP


def fb(x):
    """IEEE float32 bits of x"""
    return struct.unpack('<I', struct.pack('<f', x))[0]


def bf(b):
    return struct.unpack('<f', struct.pack('<I', b & 0xFFFFFFFF))[0]


def f32(x):
    return bf(fb(x))


def fp_of(size, sp=None):
    """the frame pointer PP_FRAME(_fp, size) gives a port entered with the stack pointer sp"""
    return ((SP if sp is None else sp) - size) & ~7 & 0xFFFFFFFF


def _dot(v, m):
    t = Fraction(v[0]) * Fraction(m[0]) + Fraction(v[1]) * Fraction(m[1]) + Fraction(v[2]) * Fraction(m[2])
    return f32(float(t))


def mat3_mul_vec3(vec, mat):
    """out[k] = vec . row k of mat"""
    return [_dot(vec, mat[3 * k:3 * k + 3]) for k in range(3)]


def vec3_mul_mat3(vec, mat):
    """out[k] = vec . column k of mat"""
    return [_dot(vec, [mat[k], mat[3 + k], mat[6 + k]]) for k in range(3)]


def kid_vec(D, addr, vec_addr, out_addr, mat_addr, out):
    """a mat3_mul_vec3 / vec3_mul_mat3 call that writes the three floats `out` at out_addr"""
    return D.kid(addr, [vec_addr, out_addr, mat_addr], 0, [(out_addr + 4 * i, fb(out[i])) for i in range(3)])


IDENT = [1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0]

INTERPOLATE = 0x800CFDEC
KF = 102          # dcc_lib KIND of a float argument


def kid_args(D, addr, args, chg=()):
    """a call with mixed arguments: ('i', value) or ('f', float) each; chg = [(address, word)]"""
    k = D.kid(addr, [], 0, chg)
    k['args'] = [((KF, fb(v)) if t == 'f' else (D.KIND_I, v & 0xFFFFFFFF)) for t, v in args]
    return k
