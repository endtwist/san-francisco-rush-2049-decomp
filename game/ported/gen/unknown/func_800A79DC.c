/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A79DC
 *   ROM addr : 0x800A79DC   size: 24 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800A79DC.c (byte-matched; lock src/blob/func_800A79DC.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800A79DC.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800A79DC(s32 arg0);

/* func_800A79DC @ 0x800A79DC: mechanically ported by port.py */
void pp_func_800A79DC(s32 arg0)
{
    {
        pp_st_s8(((u32)((((u32)(((u32)((((((u32)(((arg0 << 5)))) + 2148794368u)))))) + (u32)((3078)) * 1u)))), ((s8)(2)));
    }
}

PPRet pp_thunk_func_800A79DC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800A79DC((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800A79DC = { "func_800A79DC", 0x800A79DCu, "i", 'v', 32, pp_thunk_func_800A79DC, 'g' };
