/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800B9338
 *   ROM addr : 0x800B9338   size: 112 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/func_800B9338.c (byte-matched; lock src/blob/func_800B9338.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800B9338.c (see docs/058). */
#include "pp_rt.h"

s16 pp_func_800B9338(s16 arg0, s16 arg1);

/* func_800B9338 @ 0x800B9338: mechanically ported by port.py */
s16 pp_func_800B9338(s16 arg0, s16 arg1)
{
    {
        if ((((((s32)(arg0)) + 1)) == ((s32)(pp_ld_u16((((u32)((((u32)((((u32)((0x8012E5E8u))))) + (u32)(((((s32)(arg1)) * 8))) * 1u))))))))))
            {
                return pp_ld_s16((((u32)((((u32)(((u32)((((u32)((((u32)(((((s32)(pp_ld_s16((((u32)((((u32)((((u32)((0x80151CE8u))))) + (u32)(2) * 1u)))))))) * 80))) * 1u + (u32)((((u32)((((0, 0x80151CE8u))))))))))))) + (u32)(((((s32)(arg1)) * 2))) * 1u)) + (u32)(48) * 1u))))));
            }
        return ((s16)(((((((u32)(arg0)) & 4294967295u)) + ((u32)(1))))));
    }
}

PPRet pp_thunk_func_800B9338(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_800B9338((s16)a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800B9338 = { "func_800B9338", 0x800B9338u, "ii", 'i', 16, pp_thunk_func_800B9338, 'g' };
