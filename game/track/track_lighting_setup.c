/*
 * track_lighting_setup — runs the update for the current game mode.
 *
 * Switches on the mode word 0x8014A110: modes 0 and 3 run race_stats_commit, 1
 * place_cars_in_order, 2 assign_drones, 4 audio_update_a, 5 graphics_chunk_b
 * and 6 graphics_chunk.
 *
 * ROM: 0x800F5EF8 (152 bytes)
 */
#include "pp_rt.h"

void pp_track_lighting_setup(void);

/* track_lighting_setup @ 0x800F5EF8 */
void pp_track_lighting_setup(void)
{
    {
        switch (pp_ld_s32(0x8014A110u))
            {
                case 0:
                    case 3:
                        pp_call_v(0x800F56E0u, "", "race_stats_commit", 0);
                break;
                case 1:
                    pp_call_v(0x800F54C0u, "", "place_cars_in_order", 0);
                break;
                case 2:
                    pp_call_v(0x800F4FECu, "", "assign_drones", 0);
                break;
                case 4:
                    pp_call_v(0x800F4D94u, "", "audio_update_a", 0);
                break;
                case 5:
                    pp_call_v(0x800F4B8Cu, "", "graphics_chunk_b", 0);
                break;
                case 6:
                    pp_call_v(0x800F497Cu, "", "graphics_chunk", 0);
                break;
            }
    }
}

PPRet pp_thunk_track_lighting_setup(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_track_lighting_setup();
    return r;
}
const PPPortInfo pp_info_track_lighting_setup = { "track_lighting_setup", 0x800F5EF8u, "", 'v', 32, pp_thunk_track_lighting_setup, 'g' };
