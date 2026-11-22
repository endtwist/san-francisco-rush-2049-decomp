/*
 * init_state_begin — loads the race options into the game's working variables for the new game mode.
 *
 * Outside attract mode (game state bit 8) it first writes the 21 user option bytes
 * (table at 0x80146108) into the profile of each local player. It then copies the
 * common options into their working variables (volume and display options among them)
 * and applies the settings of the current game mode (0x8014A110, modes 0 to 6): total
 * laps, the opponent count, mirror mode, the weapons and damage switches, difficulty
 * (diff), the elimination rule and so on. Some of those come from the options
 * table, some are fixed per mode and in mode 3 they come from the circuit
 * session and the player's profile. In attract mode the settings are fixed demo values (3 laps
 * and so on). Finally, for game states whose bits are in the mask 0x7BF0FFFE, the two
 * switches at 0x80140A04 and 0x8013F1D9 are cleared.
 *
 * dc-direct: 0x800B4818=save/profile_option_set.c
 * ROM: 0x800C9BE0 (1816 bytes)
 * Native: the 21 option bytes are read through a switch over the members (byte 17 of the original's run is the global unk_80146119: the model keeps it apart); the
 * circuit rows of mode 3 are circuit_schedule[race_index] (bytes 0 to 2) and arr_801543D8[race_index] (bytes 3 and 4); the player's profile is the ProfileOwner chain
 * that the thunk builds from players[current].handle_48 (session bytes b5 and b7 at profile +1785 and +1787); profile_option_set is a direct call with the typed handle.
 *
 * dc-vary: 80146124=02000000; 80146124=01000000; 80146124=03000000
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/profile_types.h"
#include "native/nat_thunk.h"
#include "rom_calls.h"

void pp_init_state_begin(const ProfileOwner *owner);
void pp_profile_option_set(ProfileRef *handle, u8 selector, s8 value);

/* the byte at 0x80146108 + i of the original's option run (i < 21) */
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
    case 17: return (s8)unk_80146119;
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
            if (NAT_AT(players, i).handle_48 != 0) {
                for (setting = 0; setting < 21; setting++) {
                    pp_profile_option_set((ProfileRef *)NAT_AT(players, i).handle_48, (u8)setting, option_byte(setting));   /* default_car_t and ProfileRef are the same one-word handle */
                }
            }
        }
    }
    unk_80156B88.unk_54 = options.value;
    unk_80156CBC.unk_2C = options.radar_on;
    clock_on = options.clock_on;
    hud_options_8015B24C.clock_enabled = options.countdown_clock_on;
    hud_8015B25C.tach_on = options.tach_on;
    speedo_on = options.speedo_on;
    hud_options.show_lap_place_counters = options.counters_on;
    hud_80161394.shifter_on = options.shifter_on;
    metric = options.metric;
    unk_801613A8 = options.player_arrows;
    hud_80161394.wrong_way_on = options.wrong_way_on;
    if (gstate & 8) {
        total_laps = 3;
        unk_80142724 = 6;
        hhigh = 0;
        mirror_b.unk_0_0 = 0;
        mirror_c = 0;
        unk_8013F1D8 = 0;
        unk_80142726 = 0;
        unk_8015439C.unk_2C = 1;
        diff = 2;
        unk_80150EFC.unk_0 = 2;
        elimination_rule = 0;
    } else {
        switch (game_mode) {
        case 0:
            total_laps = options.track_value;
            unk_80142724 = options.extra_cars;
            if (num_humans >= 3)
                unk_80142724 = 0;
            hhigh = options.track_variant;
            configuration_mode = options.mirror_mode;
            mirror_b.unk_0_0 = (s8)(configuration_mode > 0);
            mirror_c = (s8)(configuration_mode >= 2);
            unk_8013F1D8 = options.unk_1D;
            unk_80142726 = options.unk_1E;
            unk_8015439C.unk_2C = options.ai_difficulty;
            diff = options.diff;
            unk_80150EFC.unk_0 = options.unk_1A;
            elimination_rule = options.elimination_rule;
            hud_8015F734.odometer_on = options.odometer_on;
            unk_801613A9 = options.coin_display;
            break;
        case 1:
            total_laps = 1;
            unk_80142724 = 0;
            hhigh = options.track_variant;
            configuration_mode = options.mirror_mode;
            mirror_b.unk_0_0 = (s8)(configuration_mode > 0);
            mirror_c = (s8)(configuration_mode >= 2);
            unk_8013F1D8 = options.unk_1D;
            unk_80142726 = options.unk_1E;
            unk_8015439C.unk_2C = options.ai_difficulty;
            diff = options.diff;
            unk_80150EFC.unk_0 = options.unk_1A;
            elimination_rule = 0;
            hud_8015F734.odometer_on = options.odometer_on;
            unk_801613A9 = options.coin_display;
            break;
        case 2:
            total_laps = 3;
            unk_80142724 = 0;
            hhigh = options.track_variant;
            mirror_b.unk_0_0 = 0;
            mirror_c = 0;
            unk_8013F1D8 = options.unk_1D;
            unk_80142726 = 0;
            unk_8015439C.unk_2C = 1;
            diff = 2;
            old_track_flag = options.unk_19;
            unk_80150EFC.unk_0 = 0;
            elimination_rule = 0;
            hud_8015F734.odometer_on = options.odometer_on;
            unk_801613A9 = options.coin_display;
            break;
        case 3: {
            const NlProfSession *session;

            total_laps = 3;
            unk_80142724 = 5;
            hhigh = (s8)NAT_AT(circuit_schedule, circuit.race_index).direction;
            mirror_b.unk_0_0 = (s8)NAT_AT(circuit_schedule, circuit.race_index).mirror;
            mirror_c = 0;
            unk_8013F1D8 = (s8)NAT_AT(arr_801543D8, circuit.race_index).unk_3;
            unk_80142726 = (s8)NAT_AT(arr_801543D8, circuit.race_index).unk_4;
            unk_8015439C.unk_2C = 1;
            if (owner == NULL)
                pp_fault("init_state_begin: no profile for the current player", 0);
            session = &owner->object->resource->fields->session;
            diff = (s8)session->b7;
            unk_80150EFC.unk_0 = 2;
            elimination_rule = (s8)session->b5;
            hud_8015F734.odometer_on = options.odometer_on;
            unk_801613A9 = options.coin_display;
            break;
        }
        case 4:
            total_laps = 1;
            unk_80142724 = 0;
            hhigh = 0;
            configuration_mode = options.mirror_mode;
            mirror_b.unk_0_0 = (s8)(configuration_mode > 0);
            mirror_c = (s8)(configuration_mode >= 2);
            unk_8013F1D8 = 0;
            unk_80142726 = options.unk_1E;
            unk_8015439C.unk_2C = options.ai_difficulty;
            diff = 0;
            unk_80150EFC.unk_0 = 0;
            elimination_rule = 0;
            stunt_rules.win_type = options.stunt_win_type;
            unk_801407DC = options.unk_21;
            stunt_rules.score_limit = options.stunt_score_limit;
            stunt_rules.time_limit_minutes = options.stunt_time_limit_minutes;
            unk_80140AD8 = options.unk_24;
            unk_80156B88.unk_54 = 0;
            hud_8015F734.odometer_on = 0;
            unk_801613A9 = options.coin_display;
            break;
        case 5:
            total_laps = 1;
            unk_80142724 = 0;
            hhigh = 0;
            configuration_mode = options.mirror_mode;
            mirror_b.unk_0_0 = (s8)(configuration_mode > 0);
            mirror_c = (s8)(configuration_mode >= 2);
            unk_8013F1D8 = 0;
            unk_80142726 = 0;
            unk_8015439C.unk_2C = options.ai_difficulty;
            diff = 0;
            unk_80150EFC.unk_0 = 0;
            elimination_rule = 0;
            unk_80156B88.unk_54 = 0;
            hud_8015F734.odometer_on = 0;
            unk_801613A9 = 0;
            break;
        case 6:
            total_laps = 1;
            unk_80142724 = 0;
            hhigh = 0;
            configuration_mode = options.mirror_mode;
            mirror_b.unk_0_0 = (s8)(configuration_mode > 0);
            mirror_c = (s8)(configuration_mode >= 2);
            unk_8013F1D8 = 0;
            unk_80142726 = options.unk_1E;
            unk_8015439C.unk_2C = options.ai_difficulty;
            diff = 0;
            unk_80150EFC.unk_0 = 0;
            elimination_rule = 0;
            speedo_on = 0;
            battle_rules.win_type = options.battle_win_type;
            battle_rules_80142510.kill_limit = options.battle_kill_limit;
            battle_rules.time_limit_minutes = options.battle_time_limit_minutes;
            unk_80156B88.unk_54 = 0;
            hud_8015F734.odometer_on = 0;
            unk_801613A9 = 0;
            break;
        }
    }
    if (gstate & 2080636926) {
        mirror_b.unk_0_0 = 0;
        mirror_c = 0;
    }
}

PPRet pp_thunk_init_state_begin(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_init_state_begin(unk_801543D4 < 4 ? nat_profile_owner_view(nat_map_n64(players[unk_801543D4].handle_48)) : NULL);
    return r;
}
const PPPortInfo pp_info_init_state_begin = { "init_state_begin", 0x800C9BE0u, "", 'v', 32, pp_thunk_init_state_begin, 'g' };
