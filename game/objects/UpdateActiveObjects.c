/*
 * UpdateActiveObjects — runs the callbacks of the active object list.
 *
 * The list is blit_pool (hud.blit_active_count entries). Each blit whose callback (anim_func)
 * is set and whose name is not -1 is called with the blit as its argument. When the callback returns 0 the blit is removed with
 * RemoveBlit and the same list index is examined again.
 *
 * ROM: 0x800F733C (192 bytes)
 */
#include "native/array_idx.h"
#include "native/layout.h"
#include "hud/blit_native.h"

void UpdateActiveObjects(void);

void UpdateActiveObjects(void)
{
    s32 i;

    for (i = 0; i < hud.blit_active_count; i++) {
        Blit *blit = blit_pool[array_idx(i, 200)].blit;

        /* the callback of the blit: blit_anim_run runs it */
        if (blit->anim_func != NULL && blit->name != PTR_NONE && blit_anim_run(blit) == 0) {
            RemoveBlit(blit);
            i--;   /* the slot now holds another blit: examine the same index again */
        }
    }
}
