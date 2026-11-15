/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800DC080
 *   ROM addr : 0x800DC080   size: 160 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800DC080.c (byte-matched; lock src/blob/func_800DC080.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800DC080.c (see docs/058). */
#include "pp_rt.h"

s16 pp_func_800DC080(s16 arg0, s16 arg1);

/* func_800DC080 @ 0x800DC080: mechanically ported by port.py */
s16 pp_func_800DC080(s16 arg0, s16 arg1)
{
    {
        if ((((((s32)(arg0)) == 0)) && ((((s32)(pp_ld_s16((((u32)((((u32)((((u32)((0x80151CE8u))))) + (u32)(2) * 1u)))))))) > 0))))
            {
                return arg0;
            }
        if ((((((s32)(arg0)) == 0)) || ((((s32)(arg0)) == ((s32)(pp_ld_s16((((((u32)((((u32)((((u32)((0x80151CE8u))))) + (u32)(48) * 1u))))) + (u32)(pp_ld_s16((((u32)((((u32)((((u32)((0x80151CE8u))))) + (u32)(2) * 1u))))))) * 80u) + (u32)(arg1) * 2u))))))))
            {
                return ((s16)(((((s32)(pp_ld_u16((((u32)((((u32)((((u32)((0x8012E5E8u))))) + (u32)(((((s32)(arg1)) * 8))) * 1u)))))))) - 1))));
            }
        return ((s16)(((((s32)(arg0)) - 1))));
    }
}

PPRet pp_thunk_func_800DC080(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_800DC080((s16)a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800DC080 = { "func_800DC080", 0x800DC080u, "ii", 'i', 16, pp_thunk_func_800DC080, 'g' };
