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
 */
#include "pp_rt.h"

static f32 pp_asin_acos_kernel(f32 x, s32 flag);
static f32 pp_select_screen_update(f32 input);
void pp_quat_slerp(f32 frac, u32 q1, u32 q2, u32 qr);

static /* asin_acos_kernel @ 0x8009C3F8 */
f32 pp_asin_acos_kernel(f32 x, s32 flag)
{
    {
        f32 g;
        f32 y;
        f32 r;
        s32 i;
        y = fabsf(x);
        i = flag;
        if (y < 2.3e-10f)
            {
                r = y;
            }
        else
            if (y >= 1.0f)
                {
                    r = 1.5707964f;
                }
            else
                {
                    if (y > 0.5f)
                        {
                            i = 1 - flag;
                            g = ((0.5f - y) + 0.5f) / 2.0f;
                            y = sqrtf(g);
                            y = -(y + y);
                        }
                    else
                        {
                            g = y * y;
                        }
                    r = ((((((-0.69674575f * g + 10.152522f) * g + -39.68886f) * g + 57.20823f) * g + -27.368494f) * g) / (((((g + -23.823858f) * g + 150.95271f) * g + -381.86304f) * g + 417.14432f) * g + -164.21097f)) * y + y;
                }
        if (flag != 0)
            {
                if (x < 0.0f)
                    {
                        r = (pp_ld_f32(0x8011F010u + (u32)(i + 2) * 4u) + r) + pp_ld_f32(0x8011F010u + (u32)(i + 2) * 4u);
                    }
                else
                    {
                        r = (pp_ld_f32(0x8011F010u + (u32)i * 4u) - r) + pp_ld_f32(0x8011F010u + (u32)i * 4u);
                    }
            }
        else
            {
                r = (pp_ld_f32(0x8011F010u + (u32)i * 4u) + r) + pp_ld_f32(0x8011F010u + (u32)i * 4u);
                if (x < 0.0f)
                    {
                        r = -r;
                    }
            }
        return r;
    }
}

static /* acos of the dot product, 0x800BFD68: asin_acos_kernel(input, 1) */
f32 pp_select_screen_update(f32 input)
{
    {
        return pp_asin_acos_kernel(input, 1);
    }
}

/* quat_slerp @ 0x800BFD8C */
void pp_quat_slerp(f32 frac, u32 q1, u32 q2, u32 qr)
{
    {
        f32 dp;
        f32 theta;
        f32 sint;
        f32 isint;
        f32 X1;
        f32 X2;
        s32 i;
        if (frac < 0.001f)
            {
                pp_st_f32(qr + 0 * 4u, pp_ld_f32(q1 + 0 * 4u)), pp_st_f32(qr + 1 * 4u, pp_ld_f32(q1 + 1 * 4u)), pp_st_f32(qr + 2 * 4u, pp_ld_f32(q1 + 2 * 4u)), pp_st_f32(qr + 3 * 4u, pp_ld_f32(q1 + 3 * 4u));
                return;
            }
        else
            if (frac > 0.999f)
                {
                    pp_st_f32(qr + 0 * 4u, pp_ld_f32(q2 + 0 * 4u)), pp_st_f32(qr + 1 * 4u, pp_ld_f32(q2 + 1 * 4u)), pp_st_f32(qr + 2 * 4u, pp_ld_f32(q2 + 2 * 4u)), pp_st_f32(qr + 3 * 4u, pp_ld_f32(q2 + 3 * 4u));
                    return;
                }
        dp = (((pp_ld_f32(q1 + 0 * 4u) * pp_ld_f32(q2 + 0 * 4u) + pp_ld_f32(q1 + 1 * 4u) * pp_ld_f32(q2 + 1 * 4u)) + pp_ld_f32(q1 + 2 * 4u) * pp_ld_f32(q2 + 2 * 4u)) + pp_ld_f32(q1 + 3 * 4u) * pp_ld_f32(q2 + 3 * 4u)) * 0.999f;
        if (dp < 0.0f)
            {
                pp_st_f32(qr + 0 * 4u, -pp_ld_f32(q2 + 0 * 4u));
                pp_st_f32(qr + 1 * 4u, -pp_ld_f32(q2 + 1 * 4u));
                pp_st_f32(qr + 2 * 4u, -pp_ld_f32(q2 + 2 * 4u));
                pp_st_f32(qr + 3 * 4u, -pp_ld_f32(q2 + 3 * 4u));
                dp = -dp;
            }
        else
            {
                pp_st_f32(qr + 0 * 4u, pp_ld_f32(q2 + 0 * 4u)), pp_st_f32(qr + 1 * 4u, pp_ld_f32(q2 + 1 * 4u)), pp_st_f32(qr + 2 * 4u, pp_ld_f32(q2 + 2 * 4u)), pp_st_f32(qr + 3 * 4u, pp_ld_f32(q2 + 3 * 4u));
            }
        if (dp < 0.98f)
            {
                theta = pp_select_screen_update(dp);
                sint = pp_call_f(0x80008730u, "f", "sinf", 1, pp_af(theta));
                isint = 1.0f / sint;
                X1 = pp_call_f(0x80008730u, "f", "sinf", 1, pp_af(((f32)1 - frac) * theta)) * isint;
                X2 = pp_call_f(0x80008730u, "f", "sinf", 1, pp_af(frac * theta)) * isint;
                for (i = 0; i < 4; i++)
                    {
                        pp_st_f32(qr + (u32)i * 4u, pp_ld_f32(q1 + (u32)i * 4u) * X1 + pp_ld_f32(qr + (u32)i * 4u) * X2);
                    }
            }
        else
            {
                for (i = 0; i < 4; i++)
                    {
                        X1 = pp_ld_f32(qr + (u32)i * 4u) - pp_ld_f32(q1 + (u32)i * 4u);
                        if (X1 > 1.0f)
                            X1 = X1 - 2.0f;
                        if (X1 < -1.0f)
                            X1 = X1 + 2.0f;
                        pp_st_f32(qr + (u32)i * 4u, pp_ld_f32(q1 + (u32)i * 4u) + frac * X1);
                        if (pp_ld_f32(qr + (u32)i * 4u) > 1.0f)
                            pp_st_f32(qr + (u32)i * 4u, pp_ld_f32(qr + (u32)i * 4u) - 2.0f);
                        else
                            if (pp_ld_f32(qr + (u32)i * 4u) < -1.0f)
                                pp_st_f32(qr + (u32)i * 4u, pp_ld_f32(qr + (u32)i * 4u) + 2.0f);
                    }
            }
    }
}

PPRet pp_thunk_quat_slerp(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_quat_slerp(a[0].v.f, a[1].v.i, a[2].v.i, a[3].v.i);
    return r;
}
const PPPortInfo pp_info_quat_slerp = { "quat_slerp", 0x800BFD8Cu, "fiii", 'v', 32, pp_thunk_quat_slerp, 'g' };
