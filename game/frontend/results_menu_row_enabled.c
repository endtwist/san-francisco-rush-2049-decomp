/*
 * results_menu_row_enabled — tells whether row `row` of the results menu is shown.
 *
 * Returns 1 unless game mode 3 turns off rows 1 to 4 (and row 5 when the current player's car has not locked its place), or mode 1 turns off rows 0,
 * 1, 2 and 5; the other modes turn off rows 2 and 5.
 *
 * ROM: 0x800F84B0 (204 bytes)
 */
#include "native/types.h"

s32 pp_results_menu_row_enabled(s32 row)
{
    s32 result = 1;

    if (game_mode == 3) {
        if (row >= 1 && row <= 4) {
            result = 0;
        }
        /* the current player indexes game_car, which holds 6 cars */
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
