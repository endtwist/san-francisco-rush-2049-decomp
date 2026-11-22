/*
 * results_stats_commit_by_mode — runs the update for the current game mode.
 *
 * Switches on game_mode (0x8014A110): modes 0 and 3 run race_stats_commit, 1
 * race_distance_stats_commit, 2 race_stats_commit_mode2, 4 stunt_stats_add, 5 profile_obstacle_stats_accumulate
 * and 6 profile_battle_stats_accumulate.
 *
 * ROM: 0x800F5EF8 (152 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

void pp_results_stats_commit_by_mode(void);
void pp_race_stats_commit(void);
void pp_race_distance_stats_commit(void);
void pp_race_stats_commit_mode2(void);
void pp_stunt_stats_add(void);
void pp_profile_obstacle_stats_accumulate(void);
void pp_profile_battle_stats_accumulate(void);

/* results_stats_commit_by_mode @ 0x800F5EF8 */
void pp_results_stats_commit_by_mode(void)
{
    switch (game_mode) {
    case 0:
    case 3:
        pp_race_stats_commit();
        break;
    case 1:
        pp_race_distance_stats_commit();
        break;
    case 2:
        pp_race_stats_commit_mode2();
        break;
    case 4:
        pp_stunt_stats_add();
        break;
    case 5:
        pp_profile_obstacle_stats_accumulate();
        break;
    case 6:
        pp_profile_battle_stats_accumulate();
        break;
    }
}

PPRet pp_thunk_results_stats_commit_by_mode(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_results_stats_commit_by_mode();
    return r;
}
const PPPortInfo pp_info_results_stats_commit_by_mode = { "results_stats_commit_by_mode", 0x800F5EF8u, "", 'v', 32, pp_thunk_results_stats_commit_by_mode, 'g' };
