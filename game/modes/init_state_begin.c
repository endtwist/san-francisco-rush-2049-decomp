/*
 * init_state_begin — loads the race options into the game's working variables for the new game mode.
 *
 * Outside attract mode (game state bit 8) it first writes the 21 user option bytes
 * (table at options) into the profile of each local player. It then copies the
 * common options into their working variables (volume and display options among them)
 * and applies the settings of the current game mode (game_mode, modes 0 to 6): total
 * laps, the opponent count, mirror mode, the weapons and damage switches, difficulty
 * (diff), the elimination rule and so on. Some of those come from the options
 * table, some are fixed per mode and in mode 3 they come from the circuit
 * session and the player's profile. In attract mode the settings are fixed demo values (3 laps
 * and so on). Finally, for game states whose bits are in the mask 0x7BF0FFFE, the two
 * switches at mirror_b and mirror_c are cleared.
 *
 * dc-direct: profile_option_set=save/profile_option_set.c
 * ROM: 0x800C9BE0 (1816 bytes)
 * Native: the 21 option bytes are read through a switch over the members (byte 17 of the original's run is the global language_chosen: the model keeps it apart); the
 * circuit rows of mode 3 are circuit_schedule[race_index] (bytes 0 to 2) and circuit_schedule[race_index] (bytes 3 and 4); the player's profile is the ProfileOwner chain
 * that nat_profile_owner_of builds from players[current].profile (session bytes b5 and b7 at profile +1785 and +1787); profile_option_set is a direct call with the typed handle.
 *
 * dc-vary: 80146124=02000000; 80146124=01000000; 80146124=03000000
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/profile_types.h"
#include "native/nat_profile_view.h"
#include "modes/modes.h"

void pp_init_state_begin(const ProfileOwner *owner);
void pp_profile_option_set(ProfileRef *handle, u8 selector, s8 value);

/* the option byte i of the original's option run (i < 21) */
static s8 option_byte(s32 i)
{
    switch (i) {
    case 0: return options.value;
    case 1: return options.radar_on;
    case 2: return options.clock_on;
    case 3: return options.countdown_clock_on;
    case 4: return options.tach_on;
    case 5: return options.speedo_on;
    case 6: return options.odometer_on;
    case 7: return options.counters_on;
    case 8: return options.shifter_on;
    case 9: return options.metric;
    case 10: return options.player_arrows;
    case 11: return options.coin_display;
    case 12: return options.music_volume;
    case 13: return options.sfx_volume;
    case 14: return options.song;
    case 15: return options.music_mode;
    case 16: return options.language;
    case 17: return (s8)language_chosen;
    case 18: return options.wrong_way_on;
    case 19: return options.screen_x_offset;
    case 20: return options.screen_y_offset;
    default: pp_fault("option_byte: index outside the 21 option bytes", (u32)i); return 0;
    }
}

/* init_state_begin @ 0x800C9BE0 */
void pp_init_state_begin(const ProfileOwner *owner)
{
    s32 i;
    s32 setting;
    s8 configuration_mode;

    if (!(gstate & 8)) {
        for (i = 0; i < num_humans; i++) {
            if (NAT_AT(players, i).profile != 0) {
                for (setting = 0; setting < 21; setting++) {
                    pp_profile_option_set((ProfileRef *)NAT_AT(players, i).profile, (u8)setting, option_byte(setting));   /* default_car_t and ProfileRef are the same one-word handle */
                }
            }
        }
    }
    gfx_stunt_map_misc.map_on = options.value;
    scene_misc_state.radar_on = options.radar_on;
    clock_on = options.clock_on;
    hud_clock.clock_enabled = options.countdown_clock_on;
    hud_tach.tach_on = options.tach_on;
    speedo_on = options.speedo_on;
    hud_options.show_lap_place_counters = options.counters_on;
    hud_shifter_wrong_way.shifter_on = options.shifter_on;
    metric = options.metric;
    player_arrows = options.player_arrows;
    hud_shifter_wrong_way.wrong_way_on = options.wrong_way_on;
    if (gstate & 8) {
        total_laps = 3;
        extra_cars = 6;
        hhigh = 0;
        mirror_b.mirrored = 0;
        mirror_c = 0;
        fog_level = 0;
        wind_level = 0;
        ai_settings.difficulty = 1;
        diff = 2;
        catchup_setting.catchup_mode = 2;
        elimination_rule = 0;
    } else {
        switch (game_mode) {
        case 0:
            total_laps = options.track_value;
            extra_cars = options.extra_cars;
            if (num_humans >= 3)
                extra_cars = 0;
            hhigh = options.track_variant;
            configuration_mode = options.mirror_mode;
            mirror_b.mirrored = (s8)(configuration_mode > 0);
            mirror_c = (s8)(configuration_mode >= 2);
            fog_level = options.fog_level;
            wind_level = options.wind_level;
            ai_settings.difficulty = options.ai_difficulty;
            diff = options.diff;
            catchup_setting.catchup_mode = options.catchup;
            elimination_rule = options.elimination_rule;
            hud_odometer.odometer_on = options.odometer_on;
            coin_display = options.coin_display;
            break;
        case 1:
            total_laps = 1;
            extra_cars = 0;
            hhigh = options.track_variant;
            configuration_mode = options.mirror_mode;
            mirror_b.mirrored = (s8)(configuration_mode > 0);
            mirror_c = (s8)(configuration_mode >= 2);
            fog_level = options.fog_level;
            wind_level = options.wind_level;
            ai_settings.difficulty = options.ai_difficulty;
            diff = options.diff;
            catchup_setting.catchup_mode = options.catchup;
            elimination_rule = 0;
            hud_odometer.odometer_on = options.odometer_on;
            coin_display = options.coin_display;
            break;
        case 2:
            total_laps = 3;
            extra_cars = 0;
            hhigh = options.track_variant;
            mirror_b.mirrored = 0;
            mirror_c = 0;
            fog_level = options.fog_level;
            wind_level = 0;
            ai_settings.difficulty = 1;
            diff = 2;
            old_track_flag = options.old_track_flag;
            catchup_setting.catchup_mode = 0;
            elimination_rule = 0;
            hud_odometer.odometer_on = options.odometer_on;
            coin_display = options.coin_display;
            break;
        case 3: {
            const NlProfSession *session;

            total_laps = 3;
            extra_cars = 5;
            hhigh = (s8)NAT_AT(circuit_schedule, circuit.race_index).direction;
            mirror_b.mirrored = (s8)NAT_AT(circuit_schedule, circuit.race_index).mirror;
            mirror_c = 0;
            fog_level = (s8)NAT_AT(circuit_schedule, circuit.race_index).fog_level;
            wind_level = (s8)NAT_AT(circuit_schedule, circuit.race_index).wind_level;
            ai_settings.difficulty = 1;
            if (owner == NULL)
                pp_fault("init_state_begin: no profile for the current player", 0);
            session = &owner->object->resource->fields->session;
            diff = (s8)session->b7;
            catchup_setting.catchup_mode = 2;
            elimination_rule = (s8)session->b5;
            hud_odometer.odometer_on = options.odometer_on;
            coin_display = options.coin_display;
            break;
        }
        case 4:
            total_laps = 1;
            extra_cars = 0;
            hhigh = 0;
            configuration_mode = options.mirror_mode;
            mirror_b.mirrored = (s8)(configuration_mode > 0);
            mirror_c = (s8)(configuration_mode >= 2);
            fog_level = 0;
            wind_level = options.wind_level;
            ai_settings.difficulty = options.ai_difficulty;
            diff = 0;
            catchup_setting.catchup_mode = 0;
            elimination_rule = 0;
            stunt_rules.win_type = options.stunt_win_type;
            stunt_toggle = options.stunt_toggle;
            stunt_rules.score_limit = options.stunt_score_limit;
            stunt_rules.time_limit_minutes = options.stunt_time_limit_minutes;
            stunt_count_limit = options.stunt_count_limit;
            gfx_stunt_map_misc.map_on = 0;
            hud_odometer.odometer_on = 0;
            coin_display = options.coin_display;
            break;
        case 5:
            total_laps = 1;
            extra_cars = 0;
            hhigh = 0;
            configuration_mode = options.mirror_mode;
            mirror_b.mirrored = (s8)(configuration_mode > 0);
            mirror_c = (s8)(configuration_mode >= 2);
            fog_level = 0;
            wind_level = 0;
            ai_settings.difficulty = options.ai_difficulty;
            diff = 0;
            catchup_setting.catchup_mode = 0;
            elimination_rule = 0;
            gfx_stunt_map_misc.map_on = 0;
            hud_odometer.odometer_on = 0;
            coin_display = 0;
            break;
        case 6:
            total_laps = 1;
            extra_cars = 0;
            hhigh = 0;
            configuration_mode = options.mirror_mode;
            mirror_b.mirrored = (s8)(configuration_mode > 0);
            mirror_c = (s8)(configuration_mode >= 2);
            fog_level = 0;
            wind_level = options.wind_level;
            ai_settings.difficulty = options.ai_difficulty;
            diff = 0;
            catchup_setting.catchup_mode = 0;
            elimination_rule = 0;
            speedo_on = 0;
            battle_rules.win_type = options.battle_win_type;
            battle_kill_rules.kill_limit = options.battle_kill_limit;
            battle_rules.time_limit_minutes = options.battle_time_limit_minutes;
            gfx_stunt_map_misc.map_on = 0;
            hud_odometer.odometer_on = 0;
            coin_display = 0;
            break;
        }
    }
    if (gstate & 2080636926) {
        mirror_b.mirrored = 0;
        mirror_c = 0;
    }
}

/* init_state_begin @ 0x800C9BE0: the profile of the current player slot */
void init_state_begin(void)
{
    const ProfileOwner *owner = current_player < 4 ? nat_profile_owner_of(players[current_player].profile) : NULL;

    pp_init_state_begin(owner);
    if (owner != NULL)
        nat_profile_owner_release(owner);
}
