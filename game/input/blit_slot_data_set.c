/*
 * blit_slot_data_set — updates the state, colour and mode of a sprite slot.
 *
 * Slot arg0 of the sprite slot table (0x80140BF0). Unless its state byte (+0x16) is 2: state = (arg1 != 0);
 * colour byte (+0x14) = arg2 when arg2 is not negative; mode (+0x0E) = arg3 when arg3 is not 0xFFFF.
 *
 * ROM: 0x80094DB0 (80 bytes)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"

void blit_slot_data_set(s32 slot, s32 state, s32 color, u16 mode);

void blit_slot_data_set(s32 slot, s32 state, s32 color, u16 mode)
{
    ui_sprites_t *s = &ui_sprites[NAT_IDX(slot, 203)];
    input_buffer_t *b = &input_buffer[NAT_IDX(slot, 200)];
    if ((s8)s->hidden != 2) {
        s->hidden = (s8)(state != 0);
        if (color >= 0) {
            b->color = (u8)color;
        }
        if (mode != 65535) {
            b->mode = (s16)mode;
        }
    }
}

PPRet pp_thunk_blit_slot_data_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    blit_slot_data_set((s32)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i, (u16)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_blit_slot_data_set = { "blit_slot_data_set", 0x80094DB0u, "iiii", 'v', 32, pp_thunk_blit_slot_data_set, 'g' };
