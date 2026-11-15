/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800BEA30
 *   ROM addr : 0x800BEA30   size: 12 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800BEA30.c (byte-matched; lock src/blob/func_800BEA30.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800BEA30.c (see docs/058). */
#include "pp_rt.h"

f32 pp_func_800BEA30(void);

/* func_800BEA30 @ 0x800BEA30: mechanically ported by port.py */
f32 pp_func_800BEA30(void)
{
    {
        return pp_ld_f32(0x8017A630u);
    }
}

PPRet pp_thunk_func_800BEA30(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_func_800BEA30();
    return r;
}
const PPPortInfo pp_info_func_800BEA30 = { "func_800BEA30", 0x800BEA30u, "", 'f', 32, pp_thunk_func_800BEA30, 'g' };
