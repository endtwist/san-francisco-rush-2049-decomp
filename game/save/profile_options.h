/*
 * profile_options.h — where the options of a profile live: the live option cells and the per-track option tables.
 *
 * The 21 general options and the 20 per-track options are stored in the profile as bytes and live in `options` while the game runs;
 * option_cell / option_cell2 give the live member of the i-th general / j-th per-track option. The per-track options sit in one of
 * four tables of the profile that the track index picks (option_table_of_track); option_table_index gives the byte of that table
 * that a selector (21 to 40) names, or -1 when the table has none for it.
 */
#ifndef SAVE_PROFILE_OPTIONS_H
#define SAVE_PROFILE_OPTIONS_H
#include "native/types.h"

/* the i-th of the 21 general options */
static inline s8 *option_cell(s32 i)
{
    s8 *const cells[21] = {
        &options.value, &options.radar_on, &options.clock_on, &options.countdown_clock_on, &options.tach_on, &options.speedo_on,
        &options.odometer_on, &options.counters_on, &options.shifter_on, &options.metric, &options.player_arrows, &options.coin_display,
        &options.music_volume, &options.sfx_volume, &options.song, &options.music_mode, &options.language, (s8 *)&language_chosen,
        &options.wrong_way_on, &options.screen_x_offset, &options.screen_y_offset,
    };

    return cells[i];
}

/* the j-th of the 20 per-track options */
static inline s8 *option_cell2(s32 j)
{
    s8 *const cells[20] = {
        &options.track_value, &options.extra_cars, &options.ai_difficulty, &options.diff, &options.old_track_flag, &options.catchup, &options.track_variant,
        &options.mirror_mode, &options.fog_level, &options.wind_level, &options.elimination_rule, &options.stunt_win_type, &options.stunt_toggle,
        &options.stunt_score_limit, &options.stunt_time_limit_minutes, &options.stunt_count_limit, &options.battle_win_type, &options.battle_kill_limit,
        &options.battle_time_limit_minutes, &options.battle_penalty_option,
    };

    return cells[j];
}

/* the per-track option table of a track index: 0 for tracks 0-5 and 19-24, 1 for 6-13, 2 for 14-17, 3 for anything else */
static inline s32 option_table_of_track(s32 track)
{
    if ((track >= 0 && track < 6) || (track >= 19 && track < 25)) {
        return 0;
    }
    if (track >= 6 && track < 14) {
        return 1;
    }
    if (track >= 14 && track < 18) {
        return 2;
    }
    return 3;
}

/* the byte (0-based) of option table `table` that `selector` names, -1 for a selector the table has no byte for */
static inline s32 option_table_index(s32 table, u8 selector)
{
    switch (selector) {
    case 21: return table == 0 ? 0 : -1;
    case 22: return table == 0 ? 1 : -1;
    case 23: return table == 0 ? 2 : 0;
    case 24: return table == 0 ? 3 : -1;
    case 26: return table == 0 ? 4 : -1;
    case 27: return table == 0 ? 5 : -1;
    case 28: return table == 0 ? 6 : 1;
    case 29: return table == 0 ? 7 : 2;
    case 30: return table == 0 ? 8 : 3;
    case 31: return table == 0 ? 9 : -1;
    case 32: return table == 2 ? 4 : -1;
    case 33: return table == 2 ? 5 : -1;
    case 34: return table == 2 ? 6 : -1;
    case 35: return table == 2 ? 7 : -1;
    case 36: return table == 2 ? 8 : -1;
    case 37: return table == 1 ? 4 : -1;
    case 38: return table == 1 ? 5 : -1;
    case 39: return table == 1 ? 6 : -1;
    case 40: return table == 1 ? 7 : -1;
    default: return -1;
    }
}

#endif
