/*
 * results_boxes_free — releases the results screen's boxes and sound handles.
 *
 * Clears the sound handle arrays of the results screen (0x80146208, 0x80149418, 0x80149778, 0x80149798, one pass per player where an array is per player), then sets 0x801148A4 and the next game state
 * (0x801174B8).
 *
 * ROM: 0x800F1114 (252 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_idx.h"
#include "rom_calls.h"
#undef ui_box_release
void pp_ui_box_release(arr_80116DE4_t *box);

void pp_results_boxes_free(void);

void pp_results_boxes_free(void)
{
    s32 i;

    if (results_80146208.sound_handles != NULL) {
        pp_ui_box_release(results_80146208.sound_handles);
        results_80146208.sound_handles = NULL;
    }
    /* one box per human player; the table has room for 4 */
    for (i = 0; i < num_humans; i++) {
        arr_80116DE4_t **box = &results_boxes[nat_idx(i, 4)].handle;
        if (*box != NULL) {
            pp_ui_box_release(*box);
            *box = NULL;
        }
    }
    for (i = 0; i < 2; i++) {
        arr_80116DE4_t **box = &results_title_boxes[nat_idx(i, 2)].handle;
        if (*box != NULL) {
            pp_ui_box_release(*box);
            *box = NULL;
        }
    }
    for (i = 0; i < 3; i++) {
        arr_80116DE4_t **box = &results_menu_boxes[nat_idx(i, 3)].handle;
        if (*box != NULL) {
            pp_ui_box_release(*box);
            *box = NULL;
        }
    }
    results.started = 0;
    gstate_next = 8388608;
}

PPRet pp_thunk_results_boxes_free(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_results_boxes_free();
    return r;
}
const PPPortInfo pp_info_results_boxes_free = { "results_boxes_free", 0x800F1114u, "", 'v', 32, pp_thunk_results_boxes_free, 'g' };
