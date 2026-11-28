/*
 * impact_state_reset -- clears one player's impact records and sound state.
 *
 * Takes a player slot. Zeroes the five ImpactPoint records of that player (force, timestamp, flag), releases the sound handle held in
 * impact_snd_handle[slot] (snd_free) and sets it to -1, then zeroes the player's impact_scrape_state, impact_scrape_timers, impact_hit_time and
 * impact_kind_time entries.
 *
 * ROM: 0x800D5BB0
 */
#include "native/types.h"
#include "native/array_bounds.h"
void snd_free(s32 h);

void pp_impact_state_reset(s16 slot);

/* Clears the impact state of one player: its five contact points, the scrape-loop sound (freed, handle -1), the scrape state and the three
 * sound timestamps. */
void pp_impact_state_reset(s16 slot)
{
    s32 k;
    for (k = 0; k < 5; k++) {
        ImpactPoint *point = &ARRAY_AT(impact_points, (s32)slot * 5 + k);
        point->flag = 0;
        point->force = 0.0f;
        point->timestamp = 0.0f;
    }
    snd_free(ARRAY_AT(impact_snd_handle, slot));
    ARRAY_AT(impact_snd_handle, slot) = -1;
    ARRAY_AT(impact_scrape_state, slot) = 0;
    ARRAY_AT(impact_scrape_timers, slot).scrape_time = 0.0f;
    ARRAY_AT(impact_hit_time, slot) = 0.0f;
    ARRAY_AT(impact_kind_time, slot) = 0.0f;
}
