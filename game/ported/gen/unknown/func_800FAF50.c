/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800FAF50
 *   ROM addr : 0x800FAF50   size: 28 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800FAF50.c (byte-matched; lock src/blob/func_800FAF50.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800FAF50.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800FAF50(void);

/* func_800FAF50 @ 0x800FAF50: mechanically ported by port.py */
void pp_func_800FAF50(void)
{
    {
        pp_st_s8(0x80152718u, ((s8)(0)));
        pp_st_s8(0x80152014u, ((s8)(((s16)(pp_ld_u16(0x80152734u))))));
    }
}

PPRet pp_thunk_func_800FAF50(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800FAF50();
    return r;
}
const PPPortInfo pp_info_func_800FAF50 = { "func_800FAF50", 0x800FAF50u, "", 'v', 32, pp_thunk_func_800FAF50, 'g' };
