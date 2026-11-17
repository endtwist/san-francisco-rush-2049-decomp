/*
 * results_stats_commit_by_mode — runs the update for the current game mode.
 *
 * Switches on the mode word 0x8014A110: modes 0 and 3 run race_stats_commit, 1
 * race_distance_stats_commit, 2 race_stats_commit_mode2, 4 stunt_stats_add, 5 profile_obstacle_stats_accumulate
 * and 6 profile_battle_stats_accumulate.
 *
 * ROM: 0x800F5EF8 (152 bytes)
 */
#include "pp_rt.h"

void pp_results_stats_commit_by_mode(void);

/* results_stats_commit_by_mode @ 0x800F5EF8 */
void pp_results_stats_commit_by_mode(void)
{
    {
        switch (pp_ld_s32(0x8014A110u))
            {
                case 0:
                    case 3:
                        pp_call_v(0x800F56E0u, "", "race_stats_commit", 0);
                break;
                case 1:
                    pp_call_v(0x800F54C0u, "", "race_distance_stats_commit", 0);
                break;
                case 2:
                    pp_call_v(0x800F4FECu, "", "race_stats_commit_mode2", 0);
                break;
                case 4:
                    pp_call_v(0x800F4D94u, "", "stunt_stats_add", 0);
                break;
                case 5:
                    pp_call_v(0x800F4B8Cu, "", "profile_obstacle_stats_accumulate", 0);
                break;
                case 6:
                    pp_call_v(0x800F497Cu, "", "profile_battle_stats_accumulate", 0);
                break;
            }
    }
}

PPRet pp_thunk_results_stats_commit_by_mode(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_results_stats_commit_by_mode();
    return r;
}
const PPPortInfo pp_info_results_stats_commit_by_mode = { "results_stats_commit_by_mode", 0x800F5EF8u, "", 'v', 32, pp_thunk_results_stats_commit_by_mode, 'g' };
