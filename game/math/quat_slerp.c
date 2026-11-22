/*
 * quat_slerp — spherical interpolation between two quaternions.
 *
 * Writes the quaternion at fraction `frac` between q1 and q2 into qr. A fraction
 * below 0.001 copies q1 and above 0.999 copies q2. The dot product is taken with q2
 * negated if it is negative (shortest path). Above a dot product of 0.98 it falls back
 * to a component-wise linear blend that wraps differences by +/-2; otherwise
 * it is the usual sin((1 - t) theta) / sin(theta) blend.
 * The file also holds a private copy of asin_acos_kernel (ROM 0x8009C3F8) and an
 * acos wrapper (ROM 0x800BFD68, asin_acos_kernel(x, 1)).
 *
 * ROM: 0x800BFD8C (852 bytes)  quat_slerp
 * ROM: 0x8009C3F8 (452 bytes)  asin_acos_kernel
 * ROM: 0x800BFD68 (36 bytes)  acos
 * Native: three float[4] through the thunk's buffers (nat_nb.h); sinf stays a registry call; the quarter-circle coefficients are asin_acos_coef[4] (index checked); the one-line wrapper select_screen_update (acos of the dot product) is inlined as asin_acos(dp, 1).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_bounds.h"
#include "native/nat.h"
#include "native/nat_nb.h"

float nat_rom_sinf(float x);
float nat_rom_cosf(float x);

void pp_quat_slerp(f32 frac, const f32 *q1, const f32 *q2, f32 *qr);

/* asin_acos_kernel @ 0x8009C3F8 (its name is a rom_calls macro): flag 0 gives asin(x), flag 1 acos(x), from the polynomial approximation and the quarter-circle coefficients asin_acos_coef[0..3]. */
static f32 asin_acos(f32 x, s32 flag)
{
    f32 g;
    f32 y;
    f32 r;
    s32 i;
    y = fabsf(x);
    i = flag;
    if (y < 2.3e-10f) {
        r = y;
    } else if (y >= 1.0f) {
        r = 1.5707964f;
    } else {
        if (y > 0.5f) {
            i = 1 - flag;
            g = ((0.5f - y) + 0.5f) / 2.0f;
            y = sqrtf(g);
            y = -(y + y);
        } else {
            g = y * y;
        }
        r = ((((((-0.69674575f * g + 10.152522f) * g + -39.68886f) * g + 57.20823f) * g + -27.368494f) * g) / (((((g + -23.823858f) * g + 150.95271f) * g + -381.86304f) * g + 417.14432f) * g + -164.21097f)) * y + y;
    }
    if (flag != 0) {
        if (x < 0.0f) {
            r = (NAT_AT(asin_acos_coef, i + 2).coef + r) + NAT_AT(asin_acos_coef, i + 2).coef;
        } else {
            r = (NAT_AT(asin_acos_coef, i).coef - r) + NAT_AT(asin_acos_coef, i).coef;
        }
    } else {
        r = (NAT_AT(asin_acos_coef, i).coef + r) + NAT_AT(asin_acos_coef, i).coef;
        if (x < 0.0f)
            r = -r;
    }
    return r;
}

/* Spherical interpolation of the quaternions q1 and q2 (four floats each) by `frac` into qr: the ends for frac outside (0.001, 0.999), q2 negated when the dot product is negative, the sine blend for angles above acos(0.98), else a linear blend wrapped into [-1, 1]. */
void pp_quat_slerp(f32 frac, const f32 *q1, const f32 *q2, f32 *qr)
{
    f32 dp;
    f32 theta;
    f32 sint;
    f32 isint;
    f32 X1;
    f32 X2;
    s32 i;
    if (frac < 0.001f) {
        qr[0] = q1[0], qr[1] = q1[1], qr[2] = q1[2], qr[3] = q1[3];
        return;
    } else if (frac > 0.999f) {
        qr[0] = q2[0], qr[1] = q2[1], qr[2] = q2[2], qr[3] = q2[3];
        return;
    }
    dp = (((q1[0] * q2[0] + q1[1] * q2[1]) + q1[2] * q2[2]) + q1[3] * q2[3]) * 0.999f;
    if (dp < 0.0f) {
        qr[0] = -q2[0];
        qr[1] = -q2[1];
        qr[2] = -q2[2];
        qr[3] = -q2[3];
        dp = -dp;
    } else {
        qr[0] = q2[0], qr[1] = q2[1], qr[2] = q2[2], qr[3] = q2[3];
    }
    if (dp < 0.98f) {
        theta = asin_acos(dp, 1);
        sint = nat_rom_sinf(theta);
        isint = 1.0f / sint;
        X1 = nat_rom_sinf(((f32)1 - frac) * theta) * isint;
        X2 = nat_rom_sinf(frac * theta) * isint;
        for (i = 0; i < 4; i++)
            qr[i] = q1[i] * X1 + qr[i] * X2;
    } else {
        for (i = 0; i < 4; i++) {
            X1 = qr[i] - q1[i];
            if (X1 > 1.0f)
                X1 = X1 - 2.0f;
            if (X1 < -1.0f)
                X1 = X1 + 2.0f;
            qr[i] = q1[i] + frac * X1;
            if (qr[i] > 1.0f)
                qr[i] = qr[i] - 2.0f;
            else if (qr[i] < -1.0f)
                qr[i] = qr[i] + 2.0f;
        }
    }
}

PPRet pp_thunk_quat_slerp(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    f32 *q1 = nb_load_f32(a[1].v.i, 4, NULL), *q2 = nb_load_f32(a[2].v.i, 4, NULL), *orig, *qr = nb_load_f32(a[3].v.i, 4, &orig);
    pp_quat_slerp(a[0].v.f, q1, q2, qr);
    nb_store_words(a[3].v.i, qr, orig, 4);
    nb_free(q1); nb_free(q2); nb_free(qr); free(orig);
    return r;
}
const PPPortInfo pp_info_quat_slerp = { "quat_slerp", 0x800BFD8Cu, "fiii", 'v', 32, pp_thunk_quat_slerp, 'g' };
