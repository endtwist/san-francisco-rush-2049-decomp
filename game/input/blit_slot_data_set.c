/*
 * blit_slot_data_set — updates the state, colour and mode of a sprite slot.
 *
 * Slot arg0 of the sprite slot table (0x80140BF0). Unless its state byte (+0x16) is 2: state = (arg1 != 0);
 * colour byte (+0x14) = arg2 when arg2 is not negative; mode (+0x0E) = arg3 when arg3 is not 0xFFFF.
 *
 * ROM: 0x80094DB0 (80 bytes)
 */
#include "pp_rt.h"
#include "records.h"

void pp_blit_slot_data_set(s32 arg0, s32 arg1, s32 arg2, u16 arg3);

void pp_blit_slot_data_set(s32 arg0, s32 arg1, s32 arg2, u16 arg3)
{
    {
        u32 temp_v0;
        s16 temp_t6;
        temp_v0 = 0x80140BF0u + (u32)arg0 * 32u;
        temp_t6 = (s16)(arg3 & 65535);
        if ((s8)pp_ld_u8(temp_v0 + 22 /*PadConfig_s.unk16*/) != 2)
            {
                pp_st_u8(temp_v0 + 22 /*PadConfig_s.unk16*/, (u8)(arg1 != 0));
                if (arg2 >= 0)
                    {
                        STR(battle_rules_x, temp_v0, color, (u8)arg2);
                    }
                if (arg3 != 65535)
                    {
                        pp_st_s16(temp_v0 + 14 /*PadConfig_s.unkE*/, temp_t6);
                    }
            }
    }
}

PPRet pp_thunk_blit_slot_data_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_blit_slot_data_set((s32)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i, (u16)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_blit_slot_data_set = { "blit_slot_data_set", 0x80094DB0u, "iiii", 'v', 32, pp_thunk_blit_slot_data_set, 'g' };
