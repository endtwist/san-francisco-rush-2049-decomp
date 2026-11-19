/*
 * race_lap_state_reset — resets the lap state for a new race.
 *
 * For each player, clears the lap index (0x80144018) and sets the split base
 * (0x80144DA8) to 6000.0. Clears the 3 x 5 high-score place table
 * (0x80151AC0) to -1.
 *
 * Native: lap_index and best_lap are the per-player arrays of native/types.h, the place table is places[3].slot[5] (PlaceRow, spec); the human count is num_humans.
 *
 * ROM: 0x800F7EB0 (140 bytes)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"

void race_lap_state_reset(void);

/* race_lap_state_reset @ 0x800F7EB0 */
void race_lap_state_reset(void)
{
    s32 i;
    s32 j;

    for (i = 0; i < num_humans; i++) {
        lap_index[NAT_IDX(i, 4)] = 0;
        best_lap[NAT_IDX(i, 1013)] = 5999.999f;
    }
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 5; j++)
            places[NAT_IDX(i, 3)].slot[NAT_IDX(j, 5)] = -1;
    }
}

PPRet pp_thunk_race_lap_state_reset(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    race_lap_state_reset();
    return r;
}
const PPPortInfo pp_info_race_lap_state_reset = { "race_lap_state_reset", 0x800F7EB0u, "", 'v', 32, pp_thunk_race_lap_state_reset, 'g' };
