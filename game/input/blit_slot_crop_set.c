/*
 * blit_slot_crop_set — sets the four rectangle bounds of a sprite slot.
 *
 * Slot `slot` of the sprite table gets t0 = arg1, s0 = arg3, t1 = arg2 and s1 = arg4. A negative argument selects a default: 0 for
 * arg1 and arg3, the slot's height minus 1 for arg2 and its width minus 1 for arg4.
 *
 * ROM: 0x80094E00 (136 bytes)
 */
#include "native/nat_idx.h"
#include "native/types.h"

void blit_slot_crop_set(s32 slot, s32 arg1, s32 arg2, s32 arg3, s32 arg4);

void blit_slot_crop_set(s32 slot, s32 arg1, s32 arg2, s32 arg3, s32 arg4)
{
    input_buffer_t *b = &input_buffer[NAT_IDX(slot, 200)];
    if (arg1 < 0) {
        b->t0 = 0;
    } else {
        b->t0 = (s16)arg1;
    }
    if (arg3 < 0) {
        b->s0 = 0;
    } else {
        b->s0 = (s16)arg3;
    }
    if (arg2 < 0) {
        b->t1 = (s16)(b->h - 1);
    } else {
        b->t1 = (s16)arg2;
    }
    if (arg4 < 0) {
        b->s1 = (s16)(b->w - 1);
        return;
    }
    b->s1 = (s16)arg4;
}
