/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800D8154
 *   ROM addr : 0x800D8154   size: 24 bytes   image: game (0x80086A50)
 *   subsystem: ai
 *   source   : SFRush2049-decomp/src/blob/func_800D8154.c (byte-matched; lock src/blob/func_800D8154.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800D8154.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_800D8154(s32 arg0);

/* func_800D8154 @ 0x800D8154: mechanically ported by port.py */
s32 pp_func_800D8154(s32 arg0)
{
    {
        s32 var_v1;
        (var_v1 = (s32)(1));
        if ((arg0 == 8))
            {
                (var_v1 = (s32)(0));
            }
        return var_v1;
    }
}

PPRet pp_thunk_func_800D8154(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_800D8154((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800D8154 = { "func_800D8154", 0x800D8154u, "i", 'i', 32, pp_thunk_func_800D8154, 'g' };
