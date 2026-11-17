/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : results_menu_row_enabled
 *   ROM addr : 0x800F84B0   size: 204 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/func_800F84B0.c (byte-matched; lock src/blob/func_800F84B0.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/frontend/results_menu_row_enabled.c (see docs/058). */
#include "pp_rt.h"

s32 pp_results_menu_row_enabled(s32 arg0);

/* results_menu_row_enabled @ 0x800F84B0: mechanically ported by port.py */
s32 pp_results_menu_row_enabled(s32 arg0)
{
    {
        s32 result = 1;
        if (pp_ld_s32(0x8014A110u) == 3)
            {
                if (arg0 == 1 || arg0 == 2 || arg0 == 3 || arg0 == 4)
                    {
                        result = 0;
                    }
                if (arg0 == 5 && pp_ld_s8(0x80152907u + (u32)(pp_ld_u8(0x801543D4u) * 952) * 1u) == 0)
                    {
                        result = 0;
                    }
            }
        else
            if (pp_ld_s32(0x8014A110u) == 1)
                {
                    if (arg0 == 0 || arg0 == 1 || arg0 == 2 || arg0 == 5)
                        {
                            result = 0;
                        }
                }
            else
                {
                    if (arg0 == 5 || arg0 == 2)
                        {
                            result = 0;
                        }
                }
        return result;
    }
}

PPRet pp_thunk_results_menu_row_enabled(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_results_menu_row_enabled((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_results_menu_row_enabled = { "results_menu_row_enabled", 0x800F84B0u, "i", 'i', 32, pp_thunk_results_menu_row_enabled, 'g' };
