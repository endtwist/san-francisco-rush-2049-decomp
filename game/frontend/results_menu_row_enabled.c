/*
 * results_menu_row_enabled — tells whether row i of the results menu is shown.
 *
 * Returns 1 unless game mode (0x8014A110) 3 turns off rows 1 to 4 (and row 5 when the player's car byte is 0), or mode 1 turns off rows 0, 1, 2 and 5; further modes have their own rules.
 *
 * ROM: 0x800F84B0 (204 bytes)
 */
#include "pp_rt.h"
#include "state.h"

s32 pp_results_menu_row_enabled(s32 arg0);

s32 pp_results_menu_row_enabled(s32 arg0)
{
    {
        s32 result = 1;
        if (LD(g_game_mode) == 3)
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
            if (LD(g_game_mode) == 1)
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
