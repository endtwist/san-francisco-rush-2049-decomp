/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800FBE30
 *   ROM addr : 0x800FBE30   size: 48 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800FBE30.c (byte-matched; lock src/blob/func_800FBE30.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800FBE30.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800FBE30(void);

/* func_800FBE30 @ 0x800FBE30: mechanically ported by port.py */
void pp_func_800FBE30(void)
{
    {
        s16 i;
        for ((i = (s16)(((s16)(0)))); (((s32)(i)) < ((s32)(pp_ld_s16(0x8014A108u)))); (i++))
            {
            }
    }
}

PPRet pp_thunk_func_800FBE30(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800FBE30();
    return r;
}
const PPPortInfo pp_info_func_800FBE30 = { "func_800FBE30", 0x800FBE30u, "", 'v', 32, pp_thunk_func_800FBE30, 'g' };
