/*
 * results_menu_close — closes the results menu overlay.
 *
 * Calls results_menu_boxes_set(0), ui_boxes_release_all(1), removes the blit
 * whose handle is stored at 0x8011472C (if any) and clears that word, then
 * clears the flag byte 0x80114728. No parameters.
 *
 * ROM: 0x800F8754 (76 bytes)
 */
#include "pp_rt.h"

void pp_results_menu_close(void)
{
    pp_call_v(0x800F857Cu, "i", "results_menu_boxes_set", 1, pp_ai(0));
    pp_call_v(0x800B45BCu, "i", "ui_boxes_release_all", 1, pp_ai(1));
    if (pp_ld_u32(0x8011472Cu) != 0) {
        pp_call_v(0x800B358Cu, "i", "RemoveBlit", 1, pp_ai(pp_ld_u32(0x8011472Cu)));
        pp_st_u32(0x8011472Cu, 0);
    }
    pp_st_u8(0x80114728u, 0);
}

PPRet pp_thunk_results_menu_close(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_results_menu_close();
    return r;
}
const PPPortInfo pp_info_results_menu_close = { "results_menu_close", 0x800F8754u, "", 'v', 32, pp_thunk_results_menu_close, 'o' };
