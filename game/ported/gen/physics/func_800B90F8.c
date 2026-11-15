/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800B90F8
 *   ROM addr : 0x800B90F8   size: 52 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/func_800B90F8.c (byte-matched; lock src/blob/func_800B90F8.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800B90F8.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800B90F8(void);

/* func_800B90F8 @ 0x800B90F8: mechanically ported by port.py */
void pp_func_800B90F8(void)
{
    {
        s32 i;
        for ((i = (s32)(0)); (i < ((s32)(((s16)(pp_ld_u16(0x80151AD0u)))))); (i++))
            {
                pp_st_s32(((0x80124FD0u) + (u32)(i) * 4u), ((s32)(0)));
            }
    }
}

PPRet pp_thunk_func_800B90F8(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800B90F8();
    return r;
}
const PPPortInfo pp_info_func_800B90F8 = { "func_800B90F8", 0x800B90F8u, "", 'v', 32, pp_thunk_func_800B90F8, 'g' };
