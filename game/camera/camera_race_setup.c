/*
 * camera_race_setup — starts the music tempo and the car effects of each player.
 *
 * For each of the players (count in the byte 0x80152744), if the state byte
 * +2013 of the player's 2056-byte record is set and the player is not marked in
 * 0x801439F8, it calls car_model_appearance_set(slot, byte +8, 1) and marks it. It then
 * calls car_effects_update for the slot.
 *
 * ROM: 0x800F8D9C (244 bytes)
 */
#include "pp_rt.h"

void pp_camera_race_setup(void);

/* camera_race_setup @ 0x800F8D9C */
void pp_camera_race_setup(void)
{
    {
        s16 temp_s0;
        s16 var_s2;
        u32 temp_s1;
        u32 temp_v0;
        var_s2 = 0;
        if ((s8)pp_ld_u8(0x80152744u) > 0)
            {
                do
                    {
                        temp_s0 = pp_ld_s16(0x8014A250u + (u32)(var_s2 * 2056) * 1u + 1990 * 1u);
                        temp_s1 = 0x801439F8u + (u32)(s32)temp_s0 * 1u;
                        temp_v0 = 0x8014A250u + (u32)(temp_s0 * 2056) * 1u;
                        if (pp_ld_s8(temp_v0 + 2013 * 1u) != 0)
                            {
                                if (pp_ld_s8(temp_s1) == 0)
                                    {
                                        pp_call_v(0x800B200Cu, "iii", "car_model_appearance_set", 3, pp_ai((u32)temp_s0), pp_ai(pp_ld_u8(temp_v0 + 8 * 1u)), pp_ai(1));
                                    }
                                pp_st_s8(temp_s1, 1);
                                pp_call_v(0x800B0180u, "i", "car_effects_update", 1, pp_ai((u32)temp_s0));
                            }
                        var_s2 = (s16)(var_s2 + 1);
                    }
                while (var_s2 < (s8)pp_ld_u8(0x80152744u));
            }
    }
}

PPRet pp_thunk_camera_race_setup(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_camera_race_setup();
    return r;
}
const PPPortInfo pp_info_camera_race_setup = { "camera_race_setup", 0x800F8D9Cu, "", 'v', 32, pp_thunk_camera_race_setup, 'g' };
