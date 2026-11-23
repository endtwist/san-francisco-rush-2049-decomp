/*
 * blit_slot_flip_flag_set — sets or clears bit 4 of a sprite slot's flags.
 *
 * Slot arg0 of the sprite slot table (input_buffer, 32 bytes each): when arg1 is nonzero bit 0x04 of its flags
 * byte (+0x15) is set, otherwise cleared.
 *
 * ROM: 0x80094D68 (72 bytes)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"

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
