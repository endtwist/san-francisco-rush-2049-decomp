/*
 * race_all_finished_check — end-of-race test.
 *
 * Returns whether the race is over. In team mode it waits for the team, and each
 * car gets a grace period after its finish time before the race counts as over.
 *
 * ROM: 0x800E7DD0 (464 bytes)
 */
#include "pp_rt.h"
#include "state.h"

s32 pp_race_all_finished_check(void);

s32 pp_race_all_finished_check(void)
{
    {
        s16 i;
        s32 n;
        s32 result;
        s16 idx;
        if (LD(elimination_rule) != 0 && LD(g_num_humans) >= 2 && LD(g_race_state.local_finished_all_laps) != 0)
            {
                if (LD(elimination_timer) > 0.0f)
                    {
                        ST(elimination_timer, LD(elimination_timer) + LD(tick_dt));
                        if (LD(elimination_timer) > 4.0f)
                            {
                                return 1;
                            }
                    }
                else
                    {
                        for (i = 0; i < LD(g_num_humans); i++)
                            {
                                if (LD(total_laps) == LD(cars, i, laps))
                                    {
                                        ST(elimination_timer, LD(tick_dt));
                                    }
                            }
                    }
                return 0;
            }
        result = 1;
        if (LD(g_game_mode) == 2)
            {
                n = 1;
            }
        else
            {
                n = LD(g_num_cars);
            }
        for (i = 0; i < n; i++)
            {
                idx = LD(cars, i, slot);
                if (LD(cars, idx, kind) == 2)
                    {
                        if (LD(elimination_rule) == 0 || LD(total_laps) == LD(cars, idx, laps))
                            {
                                if (LD(cars, idx, magvel) > 5.0f)
                                    {
                                        result = 0;
                                        break;
                                    }
                            }
                    }
            }
        if (result != 0 && LD(g_game_mode) == 4)
            {
                return pp_ld_s16(0x8015273Au);
            }
        return result;
    }
}

PPRet pp_thunk_race_all_finished_check(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_race_all_finished_check();
    return r;
}
const PPPortInfo pp_info_race_all_finished_check = { "race_all_finished_check", 0x800E7DD0u, "", 'i', 32, pp_thunk_race_all_finished_check, 'g' };
