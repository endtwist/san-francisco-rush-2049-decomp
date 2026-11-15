/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8008C720
 *   ROM addr : 0x8008C720   size: 72 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_8008C720.c (byte-matched; lock src/blob/func_8008C720.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8008C720.c (see docs/058). */
#include "pp_rt.h"

f32 pp_func_8008C720(f32 arg0);

/* func_8008C720 @ 0x8008C720: mechanically ported by port.py */
f32 pp_func_8008C720(f32 arg0)
{
    {
        if ((arg0 > 0x0.0p+0f))
            {
                return pp_call_f(0x8008C680u, "f", "func_8008C680", 1, pp_af(arg0));
            }
        return (-pp_call_f(0x8008C680u, "f", "func_8008C680", 1, pp_af((-arg0))));
    }
}

PPRet pp_thunk_func_8008C720(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_func_8008C720((f32)a[0].v.f);
    return r;
}
const PPPortInfo pp_info_func_8008C720 = { "func_8008C720", 0x8008C720u, "f", 'f', 32, pp_thunk_func_8008C720, 'g' };
