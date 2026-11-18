/*
 * race_all_finished_check — end-of-race test.
 *
 * Returns whether the race is over. In team mode it waits for the team, and each
 * car gets a grace period after its finish time before the race counts as over.
 *
 * ROM: 0x800E7DD0 (464 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "race/native_bound.h"

s32 pp_race_all_finished_check(void);

s32 pp_race_all_finished_check(void)
{
    s16 i;
    s32 n;
    s32 result;
    s16 idx;
    if (elimination_rule != 0 && num_humans >= 2 && race_state.local_finished_all_laps != 0) {
        if (elimination_timer.unk_0 > 0.0f) {
            elimination_timer.unk_0 = elimination_timer.unk_0 + tick_dt;
            if (elimination_timer.unk_0 > 4.0f)
                return 1;
        } else {
            for (i = 0; i < num_humans; i++) {
                if (total_laps == cars[nb_idx(i, 6)].laps_7E8)
                    elimination_timer.unk_0 = tick_dt;
            }
        }
        return 0;
    }
    result = 1;
    if (game_mode == 2)
        n = 1;
    else
        n = num_cars;
    for (i = 0; i < n; i++) {
        idx = cars[nb_idx(i, 6)].slot_7C6;
        if (cars[nb_idx(idx, 6)].kind == 2) {
            if (elimination_rule == 0 || total_laps == cars[idx].laps_7E8) {
                if (cars[idx].magvel_3F0 > 5.0f) {
                    result = 0;
                    break;
                }
            }
        }
    }
    if (result != 0 && game_mode == 4)
        return (s16)roundover;
    return result;
}

PPRet pp_thunk_race_all_finished_check(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_race_all_finished_check();
    return r;
}
const PPPortInfo pp_info_race_all_finished_check = { "race_all_finished_check", 0x800E7DD0u, "", 'i', 32, pp_thunk_race_all_finished_check, 'g' };
