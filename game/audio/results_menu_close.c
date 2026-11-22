/*
 * results_menu_close — closes the results menu overlay.
 *
 * Calls pp_results_menu_boxes_set(0), pp_ui_boxes_release_all(1), removes the blit
 * whose handle is stored at 0x8011472C (if any) and clears that word, then
 * clears the flag byte 0x80114728. No parameters.
 *
 * ROM: 0x800F8754 (76 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
void pp_ui_boxes_release_all(s32 arg0);
void pp_results_menu_boxes_set(s32 mode);

void pp_results_menu_close(void);

void pp_results_menu_close(void)
{
    pp_results_menu_boxes_set(0);
    pp_ui_boxes_release_all(1);
    if (results_menu_80114728.handle != 0) {
        RemoveBlit(results_menu_80114728.handle);
        results_menu_80114728.handle = 0;
    }
    results_menu_80114728.shown = 0;
}

PPRet pp_thunk_results_menu_close(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_results_menu_close();
    return r;
}
const PPPortInfo pp_info_results_menu_close = { "results_menu_close", 0x800F8754u, "", 'v', 32, pp_thunk_results_menu_close, 'o' };
