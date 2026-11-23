/*
 * options_defaults_init — resets the player records and the options to their defaults.
 *
 * Sets the four player records (0x8014A118, 76 bytes) to port 5, inactive, no node and their index, resets the control mapping, fills the 41 option bytes (0x80146108) from option_default_get, and applies
 * them to the game globals (volumes, audio mode, cheats off).
 *
 * ROM: 0x800DE45C (1020 bytes)
 * Native: the 41 option bytes are the members of `options` in offset order (the bytes no session touched are extension members; byte 17 is the global language_chosen); the other variables are the state members of their addresses; the defaults come from option_default_get, one callee call per byte in order.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_none.h"
#include "native/nat_language.h"
#include "rom_calls.h"
#include "audio/snd_listener.h"
s8 pp_option_default_get(s32 selector);
void pp_controls_map_apply(s32 mode);
void pp_snd_cmd_music_fade_post(s32 arg0);
void pp_snd_master_volume_queue(f32 blend, f32 amount, s32 first, s32 second);

void pp_options_defaults_init(void);

/* The 41 option bytes (0x80146108) are the members of `options`, in offset order; the defaults come from the callee option_default_get, one
 * call per byte in order. The other game variables are the model's members of those addresses (heap_types.spec adds the option bytes no session
 * touched, except byte 17, the global language_chosen, the cheat halfword array and the extra-cars halfword). */
static void options_store(const s8 *d)
{
    options.value = d[0];
    options.radar_on = d[1];
    options.clock_on = d[2];
    options.countdown_clock_on = d[3];
    options.tach_on = d[4];
    options.speedo_on = d[5];
    options.odometer_on = d[6];
    options.counters_on = d[7];
    options.shifter_on = d[8];
    options.metric = d[9];
    options.player_arrows = d[10];
    options.coin_display = d[11];
    options.music_volume = d[12];
    options.sfx_volume = d[13];
    options.song = d[14];
    options.music_mode = d[15];
    options.language = d[16];
    language_chosen = d[17];
    options.wrong_way_on = d[18];
    options.screen_x_offset = d[19];
    options.screen_y_offset = d[20];
    options.track_value = d[21];
    options.extra_cars = d[22];
    options.ai_difficulty = d[23];
    options.diff = d[24];
    options.old_track_flag = d[25];
    options.catchup = d[26];
    options.track_variant = d[27];
    options.mirror_mode = d[28];
    options.fog_level = d[29];
    options.wind_level = d[30];
    options.elimination_rule = d[31];
    options.stunt_win_type = d[32];
    options.stunt_toggle = d[33];
    options.stunt_score_limit = d[34];
    options.stunt_time_limit_minutes = d[35];
    options.stunt_count_limit = d[36];
    options.battle_win_type = d[37];
    options.battle_kill_limit = d[38];
    options.battle_time_limit_minutes = d[39];
    options.battle_penalty_option = d[40];
}

void pp_options_defaults_init(void)
{
    s8 d[41];
    s32 i;

    for (i = 0; i < 4; i++) {
        players[i].port = 5;
        players[i].active = 0;
        players[i].listener = snd_listener_none();
        players[i].car_slot = (u8)i;
    }
    pp_controls_map_apply(1);
    for (i = 0; i < 41; i++) {
        d[i] = (s8)pp_option_default_get(i);
    }
    options_store(d);
    pp_snd_master_volume_queue((f32)options.sfx_volume / 1.0e1f, sfx_volume_fade, 0, 1);
    pp_snd_master_volume_queue((f32)options.music_volume / 1.0e1f, music_volume_fade, 1, 0);
    pp_snd_cmd_music_fade_post((s32)options.music_mode);
    total_laps = options.track_value;
    extra_cars = options.extra_cars;
    gfx_stunt_map_misc.map_on = options.value;
    ai_settings.difficulty = options.ai_difficulty;
    scene_misc_state.radar_on = options.radar_on;
    clock_on = options.clock_on;
    hud_clock.clock_enabled = options.countdown_clock_on;
    hud_tach.tach_on = options.tach_on;
    speedo_on = options.speedo_on;
    hud_odometer.odometer_on = options.odometer_on;
    hud_options.show_lap_place_counters = options.counters_on;
    hud_shifter_wrong_way.shifter_on = options.shifter_on;
    diff = options.diff;
    old_track_flag = options.old_track_flag;
    catchup_setting.catchup_mode = options.catchup;
    hhigh = options.track_variant;
    mirror_b.mirrored = (s8)(options.mirror_mode > 0);
    mirror_c = (s8)(options.mirror_mode >= 2);
    fog_level = options.fog_level;
    wind_level = options.wind_level;
    metric = options.metric;
    elimination_rule = options.elimination_rule;
    player_arrows = options.player_arrows;
    coin_display = options.coin_display;
    nat_language_set(options.language);
    hud_shifter_wrong_way.wrong_way_on = options.wrong_way_on;
    stunt_rules.win_type = options.stunt_win_type;
    stunt_toggle = options.stunt_toggle;
    stunt_rules.time_limit_minutes = options.stunt_time_limit_minutes;
    stunt_rules.score_limit = options.stunt_score_limit;
    stunt_count_limit = options.stunt_count_limit;
    battle_rules.win_type = options.battle_win_type;
    battle_rules.time_limit_minutes = options.battle_time_limit_minutes;
    battle_kill_rules.kill_limit = options.battle_kill_limit;
    tail_lock = 0;
    old_trans_flag = 0;
    cheat_mines_abort.cone_mines = 0;
    cheat_mines_abort.car_mines = 0;
    cheats.track_orientation_value = 0;
    mirror_a = 0;
    cheat_mines_abort.auto_abort = 0;
    human_nocrash = 0;
    cheat_invisible_car = 0;
    scenery_off.scenery_disabled = 0;
    no_brake = 0;
    cheat_super_tires = 0;
    cheat_mass.mass = 0;
    cheat_suicide_mode = 0;
    cheats.battle_paint_shop_value = cheat_allcars = cheat_alltracks = cheat_allparts = 0;
    cheat_super_speed.super_speed = 0;
    cheat_resurrect_in_place = 0;
    cheat_frame_scale = 0;
    cheat_tire_scaling = 0;
    padkind[0] = 0;
    padkind_1 = 0;
    padkind_2 = 0;
    padkind_3 = 0;
    nplayers = 1;
    num_humans = 1;
}

PPRet pp_thunk_options_defaults_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_options_defaults_init();
    return r;
}
const PPPortInfo pp_info_options_defaults_init = { "options_defaults_init", 0x800DE45Cu, "", 'v', 32, pp_thunk_options_defaults_init, 'g' };
