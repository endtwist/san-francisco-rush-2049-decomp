/*
 * options_defaults_init — resets the player records and the options to their defaults.
 *
 * Sets the four player records (0x8014A118, 76 bytes) to port 5, inactive, no node and their index, resets the control mapping, fills the 41 option bytes (0x80146108) from option_default_get, and applies
 * them to the game globals (volumes, audio mode, cheats off).
 *
 * ROM: 0x800DE45C (1020 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

void pp_options_defaults_init(void);

void pp_options_defaults_init(void)
{
    {
        s32 i;
        u32 state;
        pp_st_s8(0x8014A118u + 0 * 76u + 1 /*Config76.state*/, 5);
        pp_st_s8(0x8014A118u + 0 * 76u + 66 /*Config76.active*/, 0);
        pp_st_s32(0x8014A118u + 0 * 76u + 68 /*Config76.handle*/, -1);
        pp_st_s8(0x8014A118u + 0 * 76u + 0 /*Config76.index*/, 0);
        pp_st_s8(0x8014A118u + 1 * 76u + 1 /*Config76.state*/, 5);
        pp_st_s8(0x8014A118u + 1 * 76u + 66 /*Config76.active*/, 0);
        pp_st_s32(0x8014A118u + 1 * 76u + 68 /*Config76.handle*/, -1);
        pp_st_s8(0x8014A118u + 1 * 76u + 0 /*Config76.index*/, 1);
        pp_st_s8(0x8014A118u + 2 * 76u + 1 /*Config76.state*/, 5);
        pp_st_s32(0x8014A118u + 2 * 76u + 68 /*Config76.handle*/, -1);
        pp_st_s8(0x8014A118u + 2 * 76u + 66 /*Config76.active*/, 0);
        pp_st_s8(0x8014A118u + 2 * 76u + 0 /*Config76.index*/, 2);
        pp_st_s8(0x8014A118u + 3 * 76u + 1 /*Config76.state*/, 5);
        pp_st_s8(0x8014A118u + 3 * 76u + 66 /*Config76.active*/, 0);
        pp_st_s32(0x8014A118u + 3 * 76u + 68 /*Config76.handle*/, -1);
        pp_st_s8(0x8014A118u + 3 * 76u + 0 /*Config76.index*/, 3);
        controls_map_apply(1);
        for (i = 0; i < 41; i++)
            pp_st_s8(0x80146108u + (u32)i * 1u, (s8)option_default_get(i));
        snd_master_volume_queue((f32)pp_ld_s8(0x80146108u + 13 * 1u) / 1.0e1f, pp_ld_f32(0x80124308u), 0, 1);
        snd_master_volume_queue((f32)pp_ld_s8(0x80146108u + 12 * 1u) / 1.0e1f, pp_ld_f32(0x8012430Cu), 1, 0);
        snd_cmd_music_fade_post((s32)pp_ld_s8(0x80146108u + 15 * 1u));
        ST(total_laps, LD(g_options.laps));
        state = 0x801164A4u;
        pp_st_s16(0x80142724u, LD(g_options.extra_cars));
        pp_st_s8(0x80156BDCu, LD(g_opt));
        pp_st_s8(0x801543C8u, LD(g_options.ai_difficulty));
        pp_st_s8(0x80156CE8u, LD(g_options.radar_on));
        ST(clock_on, pp_ld_s8(0x80146108u + 2 * 1u));
        ST(hud_options.clock_enabled, LD(g_options.countdown_clock_on));
        ST(g_hud.tach_on, LD(g_options.tach_on));
        ST(speedo_on, pp_ld_s8(0x80146108u + 5 * 1u));
        ST(g_hud.odometer_on, LD(g_options.odometer_on));
        ST(hud_options.show_lap_place_counters, LD(g_options.counters_on));
        ST(g_hud.shifter_on, LD(g_options.shifter_on));
        ST(g_diff, LD(g_options.diff));
        ST(old_tracks, 4, track1, pp_ld_s8(0x80146108u + 25 * 1u));
        pp_st_s8(0x80150EFCu, pp_ld_s8(0x80146108u + 26 * 1u));
        ST(hhigh, LD(g_options.track_variant));
        ST(mirror_b, (s8)(LD(g_options.mirror_mode) > 0));
        ST(mirror_c, (s8)(LD(g_options.mirror_mode) >= 2));
        pp_st_s8(0x8013F1D8u, pp_ld_s8(0x80146108u + 29 * 1u));
        pp_st_s8(0x80142726u, pp_ld_s8(0x80146108u + 30 * 1u));
        ST(metric, pp_ld_s8(0x80146108u + 9 * 1u));
        ST(elimination_rule, pp_ld_s8(0x80146108u + 31 * 1u));
        pp_st_s8(0x801613A8u, LD(g_options.player_arrows));
        pp_st_s8(0x801613A9u, LD(g_options.coin_display));
        ST(g_language.current, LD(g_options.language));
        ST(g_hud.wrong_way_on, LD(g_options.wrong_way_on));
        ST(stunt_rules.win_type, LD(g_options.stunt_win_type));
        pp_st_s32(0x801407DCu, pp_ld_s8(0x80146108u + 33 * 1u));
        ST(stunt_rules.time_limit_minutes, LD(g_options.stunt_time_limit_minutes));
        ST(stunt_rules.score_limit, LD(g_options.stunt_score_limit));
        pp_st_s32(0x80140AD8u, pp_ld_s8(0x80146108u + 36 * 1u));
        ST(g_battle_rules.win_type, LD(g_options.battle_win_type));
        ST(g_battle_rules.time_limit_minutes, LD(g_options.battle_time_limit_minutes));
        ST(g_battle_rules.kill_limit, LD(g_options.battle_kill_limit));
        ST(tail_lock, 0);
        ST(old_trans, 4, unlocked, 0);
        ST(g_cheats.cone_mines, 0);
        ST(g_cheats.car_mines, 0);
        pp_st_s16(state + 3 * 2u, 0);
        ST(mirror_a, 0);
        ST(g_cheats.auto_abort, 0);
        ST(human_nocrash, 0);
        pp_st_s8(0x80140418u, 0);
        ST(scenery_off, 0);
        ST(g_no_brake, 0);
        pp_st_s8(0x80142DB0u, 0);
        ST(g_cheats.mass, 0);
        pp_st_s8(0x8017A634u, 0);
        pp_st_s16(state + 13 * 2u, pp_st_s16(state + 14 * 2u, pp_st_s16(state + 15 * 2u, pp_st_s16(state + 16 * 2u, 0))));
        ST(g_cheats.super_speed, 0);
        pp_st_s8(0x801407B0u, 0);
        pp_st_s8(0x801613ABu, 0);
        pp_st_s8(0x801407D0u, 0);
        pp_st_s8(0x80146180u + 1 * 1u, 0);
        pp_st_s8(0x80146180u + 2 * 1u, 0);
        pp_st_s8(0x80146180u + 3 * 1u, 0);
        pp_st_s8(0x80146180u + 0 * 1u, 0);
        ST(g_nplayers, 1);
        ST(g_num_humans, 1);
    }
}

PPRet pp_thunk_options_defaults_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_options_defaults_init();
    return r;
}
const PPPortInfo pp_info_options_defaults_init = { "options_defaults_init", 0x800DE45Cu, "", 'v', 32, pp_thunk_options_defaults_init, 'g' };
