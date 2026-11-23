/*
 * ui_boxes_release_all — releases the blits of all UI box records (the name does
 * not match).
 *
 * Walks the 16 box records. A record whose active flag is set is released when
 * `all` is nonzero or its own flag is zero: its five blits are removed with
 * RemoveBlit and cleared, and the active flag is cleared.
 *
 * ROM: 0x800B45BC (176 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
/* length of a native array (declared in game/native/types.h) */
#define MX_COUNT(a) ((s32)(sizeof(a) / sizeof((a)[0])))
#include "hud/blit_native.h"

void pp_ui_boxes_release_all(s32 arg0);

/* Releases every box that is in use and, unless `all` is set, not owned (byte +1 zero). */
void pp_ui_boxes_release_all(s32 all)
{
    s32 b;
    s32 i;
    for (b = 0; b < MX_COUNT(arr_80116DE4); b++) {
        arr_80116DE4_t *box = &arr_80116DE4[b];
        if (box->active != 0 && (all != 0 || (s8)box->own == 0)) {
            for (i = 0; i < 5; i++) {
                if (box->parts[i] != NULL) {
                    RemoveBlit(box->parts[i]);
                    box->parts[i] = NULL;
                }
            }
            box->active = 0;
        }
    }
}
