/*
 * NewBlit — takes a blit from the pool and sets it up.
 *
 * Returns 0 when 200 blits are in use (hud.blit_count). Otherwise it takes the next pointer from the pool blit_pool, sets its texture name and x, y,
 * clears its animation fields, runs InitBlit, registers a draw slot with ZOID_AddBlit (the slot index goes in the blit's render_slot), runs
 * UpdateBlit and returns the blit.
 *
 * ROM: 0x800B3704 (228 bytes)
 */
#include "native/types.h"
#include "native/nat_bounds.h"
#include "hud/blit_native.h"

Blit *pp_NewBlit(const u8 *name, s32 x, s32 y);

Blit *pp_NewBlit(const u8 *name, s32 x, s32 y)
{
    Blit *object;

    if (hud.blit_active_count >= 200)
        return NULL;
    object = NAT_AT(blit_pool, hud.blit_active_count++).blit;
    object->name = (u8 *)name;
    object->x = (s16)x;
    object->y = (s16)y;
    object->hide = 0;
    object->flip = 0;
    object->active = 1;
    object->child = NULL;
    object->anim_func = NULL;
    object->anim_id = (u32)-1;
    object->user_word = -1;
    object->spare = 0;
    InitBlit(object);
    object->render_slot = (u16)(s16)ZOID_AddBlit(object->tex_index, NULL, NULL, x, y, -1, -1);
    pp_UpdateBlit(object);
    return object;
}
