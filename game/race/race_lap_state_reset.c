/*
 * race_lap_state_reset — resets the lap state for a new race.
 *
 * For each player, clears the lap index (0x80144018) and sets the split base
 * (0x80144DA8) to 6000.0. Clears the 3 x 5 high-score place table
 * (0x80151AC0) to -1.
 *
 * ROM: 0x800F7EB0 (140 bytes)
 */
#include "pp_rt.h"
#include "state.h"

void pp_race_lap_state_reset(void);

void pp_race_lap_state_reset(void)
{
    {
        s32 i;
        s32 j;
        for (i = 0; i < LD(g_num_humans); i++)
            {
                pp_st_u8(0x80144018u + (u32)i * 1u, 0);
                pp_st_f32(0x80144DA8u + (u32)i * 4u, 5999.999f);
            }
        for (i = 0; i < 3; i++)
            {
                for (j = 0; j < 5; j++)
                    {
                        pp_st_s8(0x80151AC0u + (u32)i * 5u + (u32)j * 1u, -1);
                    }
            }
    }
}

PPRet pp_thunk_race_lap_state_reset(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_race_lap_state_reset();
    return r;
}
const PPPortInfo pp_info_race_lap_state_reset = { "race_lap_state_reset", 0x800F7EB0u, "", 'v', 32, pp_thunk_race_lap_state_reset, 'g' };
