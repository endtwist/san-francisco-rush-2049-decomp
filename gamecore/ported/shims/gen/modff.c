/* GENERATED FILE — build output of gamecore/ported/shims/gen_shims.py. DO NOT EDIT.
 *   function : modff   (libm modff)
 *   ROM addr : 0x80002A64   image: static (boot segment, 0x80000400)
 *   source   : SFRush2049-decomp/src/rom/lib_34a0.c (byte-matched: PROMOTED, full-ROM SHA-1 gate)
 *   generator: port.py 1.1 (c17a3b7533) + shims pre-pass
 * Registered in the shim table (shims/shims.c); validated by shims/shim_oracle.c (docs/060). */
#include "pp_rt.h"

f32 pp_modff(f32 input, u32 ip);

/* modff @ 0x80002A64: mechanically ported by port.py */
f32 pp_modff(f32 input, u32 ip)
{
    {
        f32 ax;
        f32 t;
        f32 x = (f32)(input);
        (ax = (f32)(((x > 0x0.0p+0f) ? x : (-x))));
        if ((ax >= 0x1.0000000000000p+23f))
            {
                pp_st_f32(ip, x);
                return 0x0.0p+0f;
            }
        else
            {
                (t = (f32)((ax + 0x1.0000000000000p+23f)));
                (t = (f32)((t - 0x1.0000000000000p+23f)));
                if ((ax < t))
                    (t = (f32)((t - 0x1.0000000000000p+0f)));
                if ((t > 0x0.0p+0f))
                    {
                    }
                else
                    (t = (f32)((-t)));
            }
        if (((x - t) == 0x1.0000000000000p+0f))
            (t = (f32)((t + 0x1.0000000000000p+0f)));
        if ((x >= 0x0.0p+0f))
            {
                pp_st_f32(ip, t);
                return (x - t);
            }
        else
            {
                pp_st_f32(ip, (-t));
                return (x + t);
            }
    }
}

PPRet pp_thunk_modff(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_modff((f32)a[0].v.f, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_modff = { "modff", 0x80002A64u, "fi", 'f', 32, pp_thunk_modff, 'g' };
