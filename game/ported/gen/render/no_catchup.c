/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : no_catchup
 *   ROM addr : 0x800A2D0C   size: 56 bytes   image: game (0x80086A50)
 *   subsystem: render
 *   source   : SFRush2049-decomp/src/blob/no_catchup.c (byte-matched; lock src/blob/no_catchup.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/no_catchup.c (see docs/058). */
#include "pp_rt.h"

void pp_no_catchup(s32 arg0, u32 arg1);

/* no_catchup @ 0x800A2D0C: mechanically ported by port.py */
void pp_no_catchup(s32 arg0, u32 arg1)
{
    {
        u32 temp_a0;
        if (arg0)
            {
            }
        (temp_a0 = (u32)(((u32)(((u32)((((u32)(((((s32)(pp_ld_u8((((u32)((((u32)((((u32)(pp_ld_s32(arg1))))) + (u32)(16) * 1u)))))))) * 16))) * 1u + (u32)((((u32)((0x80144D60u)))))))))))));
        pp_call_v(0x80091FBCu, "iii", "func_80091FBC", 3, pp_ai((u32)(temp_a0)), pp_ai((u32)(arg1)), pp_ai((u32)(pp_ld_u32((((u32)((((u32)((((u32)(temp_a0)))) + (u32)(8) * 1u)))))))));
    }
}

PPRet pp_thunk_no_catchup(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_no_catchup((s32)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_no_catchup = { "no_catchup", 0x800A2D0Cu, "ii", 'v', 32, pp_thunk_no_catchup, 'g' };
