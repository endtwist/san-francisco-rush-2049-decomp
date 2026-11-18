/*
 * RemoveBlit — releases a blit and the blits chained after it.
 *
 * For each blit of the chain (child link) it marks the blit's draw slot (ui_sprites[render_slot]) as free (state 2) and puts the blit
 * back in the pool blit_pool by swapping it with the last active entry and decrementing the active count.
 *
 * ROM: 0x800B358C (160 bytes)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"

void RemoveBlit(Blit *blit);

void RemoveBlit(Blit *blit)
{
    s32 i;

    while (blit != NULL) {
        for (i = 0; i < hud.blit_active_count; i++) {
            if (blit == blit_pool[nat_idx(i, 200)].blit)
                break;
        }
        ui_sprites[nat_idx(blit->render_slot, 203)].hidden = 2;
        hud.blit_active_count = hud.blit_active_count - 1;
        blit_pool[nat_idx(i, 200)].blit = blit_pool[nat_idx(hud.blit_active_count, 200)].blit;
        blit_pool[nat_idx(hud.blit_active_count, 200)].blit = blit;
        blit = blit->child;
    }
}

PPRet pp_thunk_RemoveBlit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    RemoveBlit((Blit *)nat_map_host(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_RemoveBlit = { "RemoveBlit", 0x800B358Cu, "i", 'v', 32, pp_thunk_RemoveBlit, 'g' };
