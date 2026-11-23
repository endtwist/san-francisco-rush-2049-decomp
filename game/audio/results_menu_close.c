/*
 * results_menu_close — closes the results menu overlay.
 *
 * Calls results_menu_boxes_set(0) and ui_boxes_release_all(1), removes the blit the results menu holds (if any) and clears the handle, then
 * clears the shown flag.
 *
 * ROM: 0x800F8754 (76 bytes)
 */
#include "native/types.h"
#include "hud/blit_native.h"
void pp_ui_boxes_release_all(s32 arg0);
void pp_results_menu_boxes_set(s32 mode);

void pp_results_menu_close(void);

void pp_results_menu_close(void)
{
    pp_results_menu_boxes_set(0);
    pp_ui_boxes_release_all(1);
    if (results_menu_state.handle != NULL) {
        RemoveBlit(results_menu_state.handle);
        results_menu_state.handle = NULL;
    }
    results_menu_state.shown = 0;
}
