/*
 * interpolate — linear blend of two float arrays by a parameter inside a range.
 *
 * Computes k = (t - lo) / (hi - lo) (k = hi - lo when the range is empty, so a zero
 * range gives k = 0), then writes out[i] = a[i] + (b[i] - a[i]) * k for n floats.
 * t is not clamped.
 *
 * ROM: 0x800CFDEC (136 bytes)
 */
#include "pp_rt.h"

void pp_interpolate(u32 a, u32 b, s16 n, f32 lo, f32 hi, f32 t, u32 out);

/* interpolate @ 0x800CFDEC */
void pp_interpolate(u32 a, u32 b, s16 n, f32 lo, f32 hi, f32 t, u32 out)
{
    {
        f32 k;
        s16 i;
        k = hi - lo;
        if (hi != lo)
            {
                k = (t - lo) / k;
            }
        for (i = 0; i < n; i++)
            {
                pp_st_f32(out + (u32)i * 4u, (pp_ld_f32(b + (u32)i * 4u) - pp_ld_f32(a + (u32)i * 4u)) * k + pp_ld_f32(a + (u32)i * 4u));
            }
    }
}

PPRet pp_thunk_interpolate(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_interpolate(a[0].v.i, a[1].v.i, (s16)a[2].v.i, a[3].v.f, a[4].v.f, a[5].v.f, a[6].v.i);
    return r;
}
const PPPortInfo pp_info_interpolate = { "interpolate", 0x800CFDECu, "iiifffi", 'v', 32, pp_thunk_interpolate, 'g' };
