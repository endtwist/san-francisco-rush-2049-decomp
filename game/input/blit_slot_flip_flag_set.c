/*
 * blit_slot_flip_flag_set — sets or clears the flip bit of a sprite slot.
 *
 * Slot `slot` of the sprite table: when `flip` is nonzero bit 0x04 of its flags is set, otherwise cleared.
 *
 * ROM: 0x80094D68 (72 bytes)
 */
#include "native/nat_idx.h"
#include "native/types.h"

void blit_slot_flip_flag_set(s32 slot, s32 flip);

void blit_slot_flip_flag_set(s32 slot, s32 flip)
{
    ui_sprites_t *s = &ui_sprites[NAT_IDX(slot, 200)];
    if (flip != 0) {
        s->flags = (u8)(s->flags | 4);
        return;
    }
    s->flags = (u8)(s->flags & 65531);
}
