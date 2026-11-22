/*
 * options_menu_leave — tears down the options screen.
 *
 * Outside the attract states it stops the screen's sounds (ui_boxes_release_all) and clears 0x80116DA4; then removes the screen's blits and releases its models.
 *
 * ROM: 0x800DA0BC (184 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "rom_calls.h"
#undef RemoveBlit
#undef scene_node_free
void RemoveBlit(Blit *blit);
void scene_node_free(s16 index, s32 free_children, s32 free_siblings);
void pp_view_frame_quads_free(void);
void pp_ui_boxes_release_all(s32 arg0);

void pp_options_menu_leave(void);

void pp_options_menu_leave(void)
{
    s32 i;

    if (!(gstate & 2080636926)) {
        pp_ui_boxes_release_all(0);
        options_menu.title_box = 0;
    }
    if (options_menu.blit != NULL) {
        RemoveBlit(options_menu.blit);
        options_menu.blit = NULL;
    }
    pp_view_frame_quads_free();
    /* the 32 rows of the slide table (0x8011650C, stride 64): each holds the model handle of its row, -1 for none */
    for (i = 0; i < 32; i++) {
        s32 handle = arr_8011650C[i].handle;

        if (handle != -1) {
            scene_node_free((s16)handle, 0, 0);
            arr_8011650C[i].handle = -1;
        }
    }
    options_menu.list_mode = 0;
    options_menu.built = 0;
}

PPRet pp_thunk_options_menu_leave(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_options_menu_leave();
    return r;
}
const PPPortInfo pp_info_options_menu_leave = { "options_menu_leave", 0x800DA0BCu, "", 'v', 32, pp_thunk_options_menu_leave, 'g' };
