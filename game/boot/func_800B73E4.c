/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800B73E4
 *   ROM addr : 0x800B73E4   size: 84 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/groups/codex_func_800B7438/group.c (byte-matched; lock src/blob/groups/codex_func_800B7438/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800B73E4.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800B73E4(void);

/* func_800B73E4 @ 0x800B73E4: mechanically ported by port.py */
void pp_func_800B73E4(void)
{
    {
        s32 i;
        if ((((s32)(pp_ld_s8(0x801147C4u))) == 0))
            {
                pp_st_s8(0x801147C4u, ((s8)(1)));
                for ((i = (s32)(0)); (i < 10); (i++))
                    pp_st_s32((0x801551E8u + (u32)(i) * 4u), 0);
            }
    }
}

PPRet pp_thunk_func_800B73E4(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800B73E4();
    return r;
}
const PPPortInfo pp_info_func_800B73E4 = { "func_800B73E4", 0x800B73E4u, "", 'v', 32, pp_thunk_func_800B73E4, 'g' };
