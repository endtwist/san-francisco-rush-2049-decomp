/*
 * blit_slot_callback_flag_set — sets or clears the "enabled" bit of a sprite slot.
 *
 * Slot arg0 of the sprite slot table (input_buffer, 32 bytes each): when arg1 is nonzero bit 0x80 of its flags
 * byte (+0x15) is set, otherwise cleared.
 *
 * ROM: 0x80094D20 (72 bytes)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"

void blit_slot_callback_flag_set(s32 slot, s32 enable);

void blit_slot_callback_flag_set(s32 slot, s32 enable)
{
    ui_sprites_t *s = &ui_sprites[NAT_IDX(slot, 203)];
    if (enable != 0) {
        s->flags = (u8)(s->flags | 128);
        return;
    }
    s->flags = (u8)(s->flags & 65407);
}
