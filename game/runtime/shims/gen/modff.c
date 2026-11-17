/* GENERATED FILE — build output of game/runtime/shims/gen_shims.py. DO NOT EDIT.
 *   function : modff   (libm modff)
 *   ROM addr : 0x80002A64   image: static (boot segment, 0x80000400)
 *   source   : SFRush2049-decomp/src/rom/lib_34a0.c (byte-matched: PROMOTED, full-ROM SHA-1 gate)
 *   generator: port.py 1.4 (26da2ad89b) + shims pre-pass
 * Registered in the shim table (shims/shims.c); validated by shims/shim_oracle.c (docs/060). */
#include "pp_rt.h"

f32 pp_modff(f32 input, u32 ip);

/* modff @ 0x80002A64: mechanically ported by port.py */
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
