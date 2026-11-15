/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800986DC
 *   ROM addr : 0x800986DC   size: 52 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800986DC.c (byte-matched; lock src/blob/func_800986DC.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800986DC.c (see docs/058). */
#include "pp_rt.h"

f32 pp_func_800986DC(f32 arg0, f32 arg1);

/* func_800986DC @ 0x800986DC: mechanically ported by port.py */
f32 pp_func_800986DC(f32 arg0, f32 arg1)
{
    {
        f32 var_f2;
        (var_f2 = (f32)(pp_ld_f32(0x80152748u)));
        if ((pp_ld_f32(0x80152748u) < arg0))
            {
                (var_f2 = (f32)((pp_ld_f32(0x80152748u) + 0x1.c200000000000p+13f)));
            }
        return (((var_f2 - arg0)) / arg1);
    }
}

PPRet pp_thunk_func_800986DC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_func_800986DC((f32)a[0].v.f, (f32)a[1].v.f);
    return r;
}
const PPPortInfo pp_info_func_800986DC = { "func_800986DC", 0x800986DCu, "ff", 'f', 32, pp_thunk_func_800986DC, 'g' };
