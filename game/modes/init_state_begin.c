/*
 * init_state_begin — loads the race options into the game's working variables for the new game mode.
 *
 * Outside attract mode (game state bit 8) it first writes the 21 user option bytes
 * (table at 0x80146108) into the profile of each local player. It then copies the
 * common options into their working variables (volume and display options among them)
 * and applies the settings of the current game mode (0x8014A110, modes 0 to 6): total
 * laps, the opponent count, mirror mode, the weapons and damage switches, difficulty
 * (diff), the elimination rule and so on. Some of those come from the options
 * table, some are fixed per mode and in mode 3 they come from the circuit session
 * and the player's profile. In attract mode the settings are fixed demo values (3 laps
 * and so on). Finally, for game states whose bits are in the mask 0x7BF0FFFE, the two
 * switches at 0x80140A04 and 0x8013F1D9 are cleared.
 *
 * ROM: 0x800C9BE0 (1816 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

void pp_init_state_begin(void);

/* init_state_begin @ 0x800C9BE0 */
void pp_init_state_begin(void)
{
    {
        s32 i;
        s32 setting;
        s8 configuration_mode;
        u32 options;
        u32 player;
        if (!(LD(g_gstate) & 8))
            {
                for (i = 0; i < LD(g_num_humans); i++)
                    {
                        if (LD(players, i, handle) != 0)
                            {
                                for (setting = 0; setting < 21; setting++)
                                    {
                                        profile_option_set(pp_ld_u32(0x8014A118u + (u32)i * 76u + 72 /*InputRecord.player*/), (u8)setting, pp_ld_s8(0x80146108u + (u32)setting * 1u));
                                    }
                            }
                    }
            }
        pp_st_s8(0x80156BDCu, LD(g_opt));
        pp_st_s8(0x80156CE8u, LD(g_options.radar_on));
        ST(clock_on, pp_ld_s8(0x80146108u + 2 * 1u));
        ST(hud_options.clock_enabled, LD(g_options.countdown_clock_on));
        ST(g_hud.tach_on, LD(g_options.tach_on));
        ST(speedo_on, pp_ld_s8(0x80146108u + 5 * 1u));
        ST(hud_options.show_lap_place_counters, LD(g_options.counters_on));
        ST(g_hud.shifter_on, LD(g_options.shifter_on));
        ST(metric, pp_ld_s8(0x80146108u + 9 * 1u));
        pp_st_s8(0x801613A8u, LD(g_options.player_arrows));
        ST(g_hud.wrong_way_on, LD(g_options.wrong_way_on));
        if (LD(g_gstate) & 8)
            {
                ST(total_laps, 3);
                pp_st_s16(0x80142724u, 6);
                ST(hhigh, 0);
                ST(mirror_b, 0);
                ST(mirror_c, 0);
                pp_st_s8(0x8013F1D8u, 0);
                pp_st_s8(0x80142726u, 0);
                pp_st_s8(0x801543C8u, 1);
                ST(g_diff, 2);
                pp_st_s8(0x80150EFCu, 2);
                ST(elimination_rule, 0);
            }
        else
            {
                switch (LD(g_game_mode))
                    {
                        case 0:
                            ST(total_laps, LD(g_options.laps));
                        pp_st_s16(0x80142724u, LD(g_options.extra_cars));
                        if (LD(g_num_humans) >= 3)
                            pp_st_s16(0x80142724u, 0);
                        ST(hhigh, LD(g_options.track_variant));
                        configuration_mode = LD(g_options.mirror_mode);
                        ST(mirror_b, (s8)(configuration_mode > 0));
                        ST(mirror_c, (s8)(configuration_mode >= 2));
                        pp_st_s8(0x8013F1D8u, pp_ld_s8(0x80146108u + 29 * 1u));
                        pp_st_s8(0x80142726u, pp_ld_s8(0x80146108u + 30 * 1u));
                        pp_st_s8(0x801543C8u, LD(g_options.ai_difficulty));
                        ST(g_diff, LD(g_options.diff));
                        pp_st_s8(0x80150EFCu, pp_ld_s8(0x80146108u + 26 * 1u));
                        ST(elimination_rule, pp_ld_s8(0x80146108u + 31 * 1u));
                        ST(g_hud.odometer_on, LD(g_options.odometer_on));
                        pp_st_s8(0x801613A9u, LD(g_options.coin_display));
                        break;
                        case 1:
                            ST(total_laps, 1);
                        pp_st_s16(0x80142724u, 0);
                        ST(hhigh, LD(g_options.track_variant));
                        configuration_mode = LD(g_options.mirror_mode);
                        ST(mirror_b, (s8)(configuration_mode > 0));
                        ST(mirror_c, (s8)(configuration_mode >= 2));
                        pp_st_s8(0x8013F1D8u, pp_ld_s8(0x80146108u + 29 * 1u));
                        pp_st_s8(0x80142726u, pp_ld_s8(0x80146108u + 30 * 1u));
                        pp_st_s8(0x801543C8u, LD(g_options.ai_difficulty));
                        ST(g_diff, LD(g_options.diff));
                        pp_st_s8(0x80150EFCu, pp_ld_s8(0x80146108u + 26 * 1u));
                        ST(elimination_rule, 0);
                        ST(g_hud.odometer_on, LD(g_options.odometer_on));
                        pp_st_s8(0x801613A9u, LD(g_options.coin_display));
                        break;
                        case 2:
                            ST(total_laps, 3);
                        pp_st_s16(0x80142724u, 0);
                        ST(hhigh, LD(g_options.track_variant));
                        ST(mirror_b, 0);
                        ST(mirror_c, 0);
                        pp_st_s8(0x8013F1D8u, pp_ld_s8(0x80146108u + 29 * 1u));
                        pp_st_s8(0x80142726u, 0);
                        pp_st_s8(0x801543C8u, 1);
                        ST(g_diff, 2);
                        ST(old_tracks, 4, track1, pp_ld_s8(0x80146108u + 25 * 1u));
                        pp_st_s8(0x80150EFCu, 0);
                        ST(elimination_rule, 0);
                        ST(g_hud.odometer_on, LD(g_options.odometer_on));
                        pp_st_s8(0x801613A9u, LD(g_options.coin_display));
                        break;
                        case 3:
                            ST(total_laps, 3);
                        pp_st_s16(0x80142724u, 5);
                        options = 0x801543D8u + (u32)LD(g_circuit.race_index) * 5u;
                        ST(hhigh, (s8)pp_ld_u8(options + 1 * 1u));
                        ST(mirror_b, (s8)pp_ld_u8(options + 2 * 1u));
                        ST(mirror_c, 0);
                        pp_st_s8(0x8013F1D8u, (s8)pp_ld_u8(options + 3 * 1u));
                        pp_st_s8(0x80142726u, (s8)pp_ld_u8(options + 4 * 1u));
                        pp_st_s8(0x801543C8u, 1);
                        player = LD(players, pp_ld_u8(0x801543D4u), handle);
                        ST(g_diff, (s8)pp_ld_u8(pp_ld_u32(pp_ld_u32(pp_ld_u32(player + 0 /*Player.state*/) + 44 /*PlayerState.profile*/) + 0 /*Profile.stats*/) + 1787 /*Stats.option_b*/));
                        pp_st_s8(0x80150EFCu, 2);
                        ST(elimination_rule, (s8)pp_ld_u8(pp_ld_u32(pp_ld_u32(pp_ld_u32(player + 0 /*Player.state*/) + 44 /*PlayerState.profile*/) + 0 /*Profile.stats*/) + 1785 /*Stats.option_a*/));
                        ST(g_hud.odometer_on, LD(g_options.odometer_on));
                        pp_st_s8(0x801613A9u, LD(g_options.coin_display));
                        break;
                        case 4:
                            ST(total_laps, 1);
                        pp_st_s16(0x80142724u, 0);
                        ST(hhigh, 0);
                        configuration_mode = LD(g_options.mirror_mode);
                        ST(mirror_b, (s8)(configuration_mode > 0));
                        ST(mirror_c, (s8)(configuration_mode >= 2));
                        pp_st_s8(0x8013F1D8u, 0);
                        pp_st_s8(0x80142726u, pp_ld_s8(0x80146108u + 30 * 1u));
                        pp_st_s8(0x801543C8u, LD(g_options.ai_difficulty));
                        ST(g_diff, 0);
                        pp_st_s8(0x80150EFCu, 0);
                        ST(elimination_rule, 0);
                        ST(stunt_rules.win_type, LD(g_options.stunt_win_type));
                        pp_st_s32(0x801407DCu, pp_ld_s8(0x80146108u + 33 * 1u));
                        ST(stunt_rules.score_limit, LD(g_options.stunt_score_limit));
                        ST(stunt_rules.time_limit_minutes, LD(g_options.stunt_time_limit_minutes));
                        pp_st_s32(0x80140AD8u, pp_ld_s8(0x80146108u + 36 * 1u));
                        pp_st_s8(0x80156BDCu, 0);
                        ST(g_hud.odometer_on, 0);
                        pp_st_s8(0x801613A9u, LD(g_options.coin_display));
                        break;
                        case 5:
                            ST(total_laps, 1);
                        pp_st_s16(0x80142724u, 0);
                        ST(hhigh, 0);
                        configuration_mode = LD(g_options.mirror_mode);
                        ST(mirror_b, (s8)(configuration_mode > 0));
                        ST(mirror_c, (s8)(configuration_mode >= 2));
                        pp_st_s8(0x8013F1D8u, 0);
                        pp_st_s8(0x80142726u, 0);
                        pp_st_s8(0x801543C8u, LD(g_options.ai_difficulty));
                        ST(g_diff, 0);
                        pp_st_s8(0x80150EFCu, 0);
                        ST(elimination_rule, 0);
                        pp_st_s8(0x80156BDCu, 0);
                        ST(g_hud.odometer_on, 0);
                        pp_st_s8(0x801613A9u, 0);
                        break;
                        case 6:
                            ST(total_laps, 1);
                        pp_st_s16(0x80142724u, 0);
                        ST(hhigh, 0);
                        configuration_mode = LD(g_options.mirror_mode);
                        ST(mirror_b, (s8)(configuration_mode > 0));
                        ST(mirror_c, (s8)(configuration_mode >= 2));
                        pp_st_s8(0x8013F1D8u, 0);
                        pp_st_s8(0x80142726u, pp_ld_s8(0x80146108u + 30 * 1u));
                        pp_st_s8(0x801543C8u, LD(g_options.ai_difficulty));
                        ST(g_diff, 0);
                        pp_st_s8(0x80150EFCu, 0);
                        ST(elimination_rule, 0);
                        ST(speedo_on, 0);
                        ST(g_battle_rules.win_type, LD(g_options.battle_win_type));
                        ST(g_battle_rules.kill_limit, LD(g_options.battle_kill_limit));
                        ST(g_battle_rules.time_limit_minutes, LD(g_options.battle_time_limit_minutes));
                        pp_st_s8(0x80156BDCu, 0);
                        ST(g_hud.odometer_on, 0);
                        pp_st_s8(0x801613A9u, 0);
                        break;
                    }
            }
        if (LD(g_gstate) & 2080636926)
            {
                ST(mirror_b, 0);
                ST(mirror_c, 0);
            }
    }
}

PPRet pp_thunk_init_state_begin(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_init_state_begin();
    return r;
}
const PPPortInfo pp_info_init_state_begin = { "init_state_begin", 0x800C9BE0u, "", 'v', 32, pp_thunk_init_state_begin, 'g' };
