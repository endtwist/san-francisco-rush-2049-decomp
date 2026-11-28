/*
 * RemoveBlit — releases a blit and the blits chained after it.
 *
 * For each blit of the chain (child link) it marks the blit's draw slot (ui_sprites[render_slot]) as free (state 2) and puts the blit
 * back in the pool blit_pool by swapping it with the last active entry and decrementing the active count.
 *
 * ROM: 0x800B358C (160 bytes)
 */
#include "native/types.h"
#include "native/array_bounds.h"

void RemoveBlit(Blit *blit)
{
    s32 i;

    while (blit != NULL) {
        for (i = 0; i < hud.blit_active_count; i++) {
            if (blit == ARRAY_AT(blit_pool, i).blit)
                break;
        }
        ARRAY_AT(ui_sprites, blit->render_slot).hidden = 2;
        hud.blit_active_count = hud.blit_active_count - 1;
        ARRAY_AT(blit_pool, i).blit = ARRAY_AT(blit_pool, hud.blit_active_count).blit;
        ARRAY_AT(blit_pool, hud.blit_active_count).blit = blit;
        blit = blit->child;
    }
}
