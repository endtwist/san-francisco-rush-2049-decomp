/*
 * blit_slot_crop_set — sets the four rectangle bounds of a sprite slot.
 *
 * Slot arg0 of the sprite slot table (0x80140BF0): +0x18 = arg1, +0x1A = arg3, +0x1C = arg2, +0x1E = arg4. A negative
 * argument selects a default: 0 for arg1 and arg3, the slot width (+0x12 or +0x10) minus 1 for arg2 and arg4.
 *
 * ROM: 0x80094E00 (136 bytes)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"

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
        b->unk_1A = 0;
    } else {
        b->unk_1A = (s16)arg3;
    }
    if (arg2 < 0) {
        b->t1 = (s16)(b->h - 1);
    } else {
        b->t1 = (s16)arg2;
    }
    if (arg4 < 0) {
        b->unk_1E = (s16)(b->w - 1);
        return;
    }
    b->unk_1E = (s16)arg4;
}

PPRet pp_thunk_blit_slot_crop_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    blit_slot_crop_set((s32)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i, (s32)a[3].v.i, (s32)a[4].v.i);
    return r;
}
const PPPortInfo pp_info_blit_slot_crop_set = { "blit_slot_crop_set", 0x80094E00u, "iiiii", 'v', 32, pp_thunk_blit_slot_crop_set, 'g' };
