/*
 * results_menu_row_enabled — tells whether row i of the results menu is shown.
 *
 * Returns 1 unless game mode (0x8014A110) 3 turns off rows 1 to 4 (and row 5 when the player's car byte is 0), or mode 1 turns off rows 0, 1, 2 and 5; further modes have their own rules.
 *
 * ROM: 0x800F84B0 (204 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"

s32 pp_results_menu_row_enabled(s32 row);

s32 pp_results_menu_row_enabled(s32 row)
{
    s32 result = 1;

    if (game_mode == 3) {
        if (row >= 1 && row <= 4) {
            result = 0;
        }
        /* the player's car record: the index is the byte at 0x801543D4, and cars are 6 (audit rule R6) */
        if (row == 5 && (current_player >= 6 || game_car[current_player].place_locked == 0)) {
            result = 0;
        }
    } else if (game_mode == 1) {
        if (row == 0 || row == 1 || row == 2 || row == 5) {
            result = 0;
        }
    } else {
        if (row == 5 || row == 2) {
            result = 0;
        }
    }
    return result;
}

PPRet pp_thunk_results_menu_row_enabled(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_results_menu_row_enabled((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_results_menu_row_enabled = { "results_menu_row_enabled", 0x800F84B0u, "i", 'i', 32, pp_thunk_results_menu_row_enabled, 'g' };
