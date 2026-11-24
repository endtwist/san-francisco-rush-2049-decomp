/*
 * ui_boxes_release_all — releases the blits of all UI box records.
 *
 * Walks the 16 box records. A record whose active flag is set is released (ui_box_release) when `all` is nonzero or its own flag is zero.
 *
 * ROM: 0x800B45BC (176 bytes)
 */
/* length of a native array (declared in game/native/types.h) */
#define MX_COUNT(a) ((s32)(sizeof(a) / sizeof((a)[0])))
#include "hud/blit_native.h"

void pp_ui_boxes_release_all(s32 arg0);
void pp_ui_box_release(UiBox *box);   /* audio/ui_box_release.c */

/* Releases every box that is in use and, unless `all` is set, not owned (own flag zero). */
void pp_ui_boxes_release_all(s32 all)
{
    s32 b;
    for (b = 0; b < MX_COUNT(ui_boxes); b++) {
        UiBox *box = &ui_boxes[b];
        if (box->active != 0 && (all != 0 || (s8)box->own == 0))
            pp_ui_box_release(box);
    }
}
