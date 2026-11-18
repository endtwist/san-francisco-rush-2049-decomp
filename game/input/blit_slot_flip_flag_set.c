/*
 * blit_slot_flip_flag_set — sets or clears bit 4 of a sprite slot's flags.
 *
 * Slot arg0 of the sprite slot table (0x80140BF0, 32 bytes each): when arg1 is nonzero bit 0x04 of its flags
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
    ui_sprites_t *s = &ui_sprites[NAT_IDX(slot, 203)];
    if (flip != 0) {
        s->flags = (u8)(s->flags | 4);
        return;
    }
    s->flags = (u8)(s->flags & 65531);
}

PPRet pp_thunk_blit_slot_flip_flag_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    blit_slot_flip_flag_set((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_blit_slot_flip_flag_set = { "blit_slot_flip_flag_set", 0x80094D68u, "ii", 'v', 32, pp_thunk_blit_slot_flip_flag_set, 'g' };
