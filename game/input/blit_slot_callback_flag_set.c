/*
 * blit_slot_callback_flag_set — sets or clears the "enabled" bit of a sprite slot.
 *
 * Slot arg0 of the sprite slot table (0x80140BF0, 32 bytes each): when arg1 is nonzero bit 0x80 of its flags
 * byte (+0x15) is set, otherwise cleared.
 *
 * ROM: 0x80094D20 (72 bytes)
 */
#include "pp_rt.h"

void pp_blit_slot_callback_flag_set(s32 arg0, s32 arg1);

void pp_blit_slot_callback_flag_set(s32 arg0, s32 arg1)
{
    {
        u32 temp_v0;
        u32 temp_v0_2;
        if (arg1 != 0)
            {
                temp_v0 = 0x80140BF0u + (u32)arg0 * 32u;
                pp_st_u8(temp_v0 + 21 /*PadConfig_s.unk15*/, (u8)(pp_ld_u8(temp_v0 + 21 /*PadConfig_s.unk15*/) | 128));
                return;
            }
        temp_v0_2 = 0x80140BF0u + (u32)arg0 * 32u;
        pp_st_u8(temp_v0_2 + 21 /*PadConfig_s.unk15*/, (u8)(pp_ld_u8(temp_v0_2 + 21 /*PadConfig_s.unk15*/) & 65407));
    }
}

PPRet pp_thunk_blit_slot_callback_flag_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_blit_slot_callback_flag_set((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_blit_slot_callback_flag_set = { "blit_slot_callback_flag_set", 0x80094D20u, "ii", 'v', 32, pp_thunk_blit_slot_callback_flag_set, 'g' };
