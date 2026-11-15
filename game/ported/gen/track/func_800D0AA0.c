/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800D0AA0
 *   ROM addr : 0x800D0AA0   size: 116 bytes   image: game (0x80086A50)
 *   subsystem: track
 *   source   : SFRush2049-decomp/src/blob/func_800D0AA0.c (byte-matched; lock src/blob/func_800D0AA0.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800D0AA0.c (see docs/058). */
#include "pp_rt.h"

f32 pp_func_800D0AA0(u32 arg0);

/* func_800D0AA0 @ 0x800D0AA0: mechanically ported by port.py */
f32 pp_func_800D0AA0(u32 arg0)
{
    {
        s8 temp_v0;
        (temp_v0 = (s8)(pp_ld_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((13)) * 1u)))))));
        if ((((s32)(temp_v0)) == 4))
            {
                return 0x1.8000000000000p-1f;
            }
        if ((((s32)(temp_v0)) == 3))
            {
                return 0x1.0000000000000p-1f;
            }
        if ((((s32)(temp_v0)) == 1))
            {
                return (-0x1.0000000000000p-2f);
            }
        if ((((s32)(temp_v0)) == 2))
            {
                return (-0x1.0000000000000p-1f);
            }
        return 0x0.0p+0f;
    }
}

PPRet pp_thunk_func_800D0AA0(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_func_800D0AA0((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800D0AA0 = { "func_800D0AA0", 0x800D0AA0u, "i", 'f', 32, pp_thunk_func_800D0AA0, 'g' };
