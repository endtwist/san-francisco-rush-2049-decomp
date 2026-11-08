/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800958B8
 *   ROM addr : 0x800958B8   size: 100 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/func_800958B8.c (byte-matched; lock src/blob/func_800958B8.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800958B8.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800958B8(void);

/* func_800958B8 @ 0x800958B8: mechanically ported by port.py */
void pp_func_800958B8(void)
{
    {
        s32 i;
        for ((i = (s32)(0)); (i < pp_ld_s32(0x801460F4u)); (i++))
            {
                if (pp_ld_s8(((pp_ld_u32(0x80144C48u) + (u32)(i) * 24u) + 0 /*.active*/)))
                    {
                        pp_st_u8(((pp_ld_u32(0x80144C48u) + (u32)(i) * 24u) + 4 /*.flag*/), ((u8)(1)));
                    }
            }
        pp_st_u8(0x8011028Cu, ((u8)(1)));
    }
}

PPRet pp_thunk_func_800958B8(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800958B8();
    return r;
}
const PPPortInfo pp_info_func_800958B8 = { "func_800958B8", 0x800958B8u, "", 'v', 32, pp_thunk_func_800958B8, 'g' };
