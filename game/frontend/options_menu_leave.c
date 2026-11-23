/*
 * options_menu_leave — tears down the options screen.
 *
 * Outside the attract states it releases the screen's UI boxes (ui_boxes_release_all) and clears options_menu.title_box. Then it removes the screen's
 * blit, frees the frame quads and the scene nodes of the slide rows, and resets the list mode and the built flag.
 *
 * ROM: 0x800DA0BC (184 bytes)
 */
#include "native/types.h"
void RemoveBlit(Blit *blit);
void scene_node_free(s16 index, s32 free_children, s32 free_siblings);
void pp_view_frame_quads_free(void);
void pp_ui_boxes_release_all(s32 arg0);


void pp_options_menu_leave(void)
{
    s32 i;

    if (!(gstate & 2080636926)) {
        pp_ui_boxes_release_all(0);
        options_menu.title_box = NULL;
    }
    if (options_menu.blit != NULL) {
        RemoveBlit(options_menu.blit);
        options_menu.blit = NULL;
    }
    pp_view_frame_quads_free();
    /* the 32 rows of options_nodes: each holds the scene node handle of its row, -1 for none */
    for (i = 0; i < 32; i++) {
        s32 handle = options_nodes[i].handle;

        if (handle != -1) {
            scene_node_free((s16)handle, 0, 0);
            options_nodes[i].handle = -1;
        }
    }
    options_menu.list_mode = 0;
    options_menu.built = 0;
}
