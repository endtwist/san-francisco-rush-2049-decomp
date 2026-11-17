/*
 * modff — libm modff: splits a float into integer and fractional parts.
 *
 * Host copy of the byte-matched C, running on the RDRAM mirror, for the routine at 0x80002A64. The
 * integer part is stored through the pointer argument and the fraction is returned.
 *
 * ROM: 0x80002A64  modff (libm)
 */
#include "pp_rt.h"

f32 pp_modff(f32 input, u32 ip);

/* modff @ 0x80002A64 */
f32 pp_modff(f32 input, u32 ip)
{
    {
        f32 ax;
        f32 t;
        f32 x = input;
        ax = x > 0.0f ? x : -x;
        if (ax >= 8388608.0f)
            {
                pp_st_f32(ip, x);
                return 0.0f;
            }
        else
            {
                t = ax + 8388608.0f;
                t = t - 8388608.0f;
                if (ax < t)
                    t = t - 1.0f;
                if (t > 0.0f)
                    {
                    }
                else
                    t = -t;
            }
        if (x - t == 1.0f)
            t = t + 1.0f;
        if (x >= 0.0f)
            {
                pp_st_f32(ip, t);
                return x - t;
            }
        else
            {
                pp_st_f32(ip, -t);
                return x + t;
            }
    }
}

PPRet pp_thunk_modff(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_modff(a[0].v.f, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_modff = { "modff", 0x80002A64u, "fi", 'f', 32, pp_thunk_modff, 'g' };
