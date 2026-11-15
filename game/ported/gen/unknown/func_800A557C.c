/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A557C
 *   ROM addr : 0x800A557C   size: 456 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800A557C.c (byte-matched; lock src/blob/func_800A557C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800A557C.c (see docs/058). */
#include "pp_rt.h"

f32 pp_func_800A557C(f32 x);

/* func_800A557C @ 0x800A557C: mechanically ported by port.py */
f32 pp_func_800A557C(f32 x)
{
    PP_FRAME(_fp, 8);
    {
        f32 xnum;
        f32 y;
        f32 f;
        f32 xden;
        if ((fabsf(x) > pp_ld_f32(0x80123B98u)))
            {
                return 0x0.0p+0f;
            }
        (y = (f32)(pp_call_f(0x80002A64u, "fi", "modff", 2, pp_af((x * pp_ld_f32(0x80123B9Cu))), pp_ai((u32)((_fp + 4))))));
        if ((fabsf(y) >= 0x1.0000000000000p-1f))
            {
                ({ u32 _t1 = (_fp + 4); pp_st_f32(_t1, (f32)((f32)pp_ld_f32(_t1) + (f32)((((x < 0x0.0p+0f)) ? (-0x1.0000000000000p+0f) : 0x1.0000000000000p+0f)))); });
            }
        (f = (f32)(pp_call_f(0x80002A64u, "fi", "modff", 2, pp_af(x), pp_ai((u32)((_fp + 0))))));
        (xnum = (f32)((((((pp_ld_f32((_fp + 0)) - (pp_ld_f32((_fp + 4)) * pp_ld_f32(0x80123BA0u)))) + f)) - (pp_ld_f32((_fp + 4)) * pp_ld_f32(0x80123BA4u)))));
        (f = (f32)(xnum));
        if ((fabsf(xnum) < pp_ld_f32(0x80123BA8u)))
            {
                (xden = (f32)(0x1.0000000000000p+0f));
            }
        else
            {
                pp_st_f32((_fp + 0), (f * f));
                (xnum = (f32)((((((((((pp_ld_f32(0x80123BACu) * pp_ld_f32((_fp + 0))) + pp_ld_f32(0x80123BB0u))) * pp_ld_f32((_fp + 0))) + pp_ld_f32(0x80123BB4u))) * pp_ld_f32((_fp + 0))) * f) + f)));
                (xden = (f32)((((((((((((pp_ld_f32(0x80123BB8u) * pp_ld_f32((_fp + 0))) + pp_ld_f32(0x80123BBCu))) * pp_ld_f32((_fp + 0))) + pp_ld_f32(0x80123BC0u))) * pp_ld_f32((_fp + 0))) + pp_ld_f32(0x80123BC4u))) * pp_ld_f32((_fp + 0))) + 0x1.0000000000000p+0f)));
            }
        if ((pp_f2i_s32(pp_ld_f32((_fp + 4))) & 1))
            {
                return (xden / (-xnum));
            }
        return (xnum / xden);
    }
}

PPRet pp_thunk_func_800A557C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_func_800A557C((f32)a[0].v.f);
    return r;
}
const PPPortInfo pp_info_func_800A557C = { "func_800A557C", 0x800A557Cu, "f", 'f', 32, pp_thunk_func_800A557C, 'g' };
