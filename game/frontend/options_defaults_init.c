/*
 * options_defaults_init — resets the player records and the options to their defaults.
 *
 * Sets the four player records (0x8014A118, 76 bytes) to port 5, inactive, no node and their index, resets the control mapping, fills the 41 option bytes (0x80146108) from option_default_get, and applies
 * them to the game globals (volumes, audio mode, cheats off).
 *
 * ROM: 0x800DE45C (1020 bytes)
 * Native: the 41 option bytes are the members of `options` in offset order (the bytes no session touched are extension members; byte 17 is the global unk_80146119); the other variables are the state members of their addresses; the defaults come from option_default_get, one callee call per byte in order.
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
 * touched, except byte 17, the global unk_80146119, the cheat halfword array and the extra-cars halfword). */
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
    unk_80146119 = d[17];
    options.wrong_way_on = d[18];
    options.screen_x_offset = d[19];
    options.screen_y_offset = d[20];
    options.track_value = d[21];
    options.extra_cars = d[22];
    options.ai_difficulty = d[23];
    options.diff = d[24];
    options.unk_19 = d[25];
    options.unk_1A = d[26];
    options.track_variant = d[27];
    options.mirror_mode = d[28];
    options.unk_1D = d[29];
    options.unk_1E = d[30];
    options.elimination_rule = d[31];
    options.stunt_win_type = d[32];
    options.unk_21 = d[33];
    options.stunt_score_limit = d[34];
    options.stunt_time_limit_minutes = d[35];
    options.unk_24 = d[36];
    options.battle_win_type = d[37];
    options.battle_kill_limit = d[38];
    options.battle_time_limit_minutes = d[39];
    options.unk_28 = d[40];
}

void pp_options_defaults_init(void)
{
    s8 d[41];
    s32 i;

    for (i = 0; i < 4; i++) {
        players[i].port = 5;
        players[i].active = 0;
        players[i].handle_44 = snd_listener_none();
        players[i].raw_0 = (u8)i;
    }
    pp_controls_map_apply(1);
    for (i = 0; i < 41; i++) {
        d[i] = (s8)pp_option_default_get(i);
    }
    options_store(d);
    pp_snd_master_volume_queue((f32)options.sfx_volume / 1.0e1f, unk_80124308, 0, 1);
    pp_snd_master_volume_queue((f32)options.music_volume / 1.0e1f, unk_8012430C, 1, 0);
    pp_snd_cmd_music_fade_post((s32)options.music_mode);
    total_laps = options.track_value;
    unk_80142724 = options.extra_cars;
    unk_80156B88.unk_54 = options.value;
    unk_8015439C.unk_2C = options.ai_difficulty;
    unk_80156CE0.unk_8 = options.radar_on;
    clock_on = options.clock_on;
    hud_options_8015B24C.clock_enabled = options.countdown_clock_on;
    hud_8015B25C.tach_on = options.tach_on;
    speedo_on = options.speedo_on;
    hud_8015F734.odometer_on = options.odometer_on;
    hud_options.show_lap_place_counters = options.counters_on;
    hud_80161394.shifter_on = options.shifter_on;
    diff = options.diff;
    old_track_flag = options.unk_19;
    unk_80150EFC.unk_0 = options.unk_1A;
    hhigh = options.track_variant;
    mirror_b.unk_0_0 = (s8)(options.mirror_mode > 0);
    mirror_c = (s8)(options.mirror_mode >= 2);
    unk_8013F1D8 = options.unk_1D;
    unk_80142726 = options.unk_1E;
    metric = options.metric;
    elimination_rule = options.elimination_rule;
    unk_801613A8 = options.player_arrows;
    unk_801613A9 = options.coin_display;
    nat_language_set(options.language);
    hud_80161394.wrong_way_on = options.wrong_way_on;
    stunt_rules.win_type = options.stunt_win_type;
    unk_801407DC = options.unk_21;
    stunt_rules.time_limit_minutes = options.stunt_time_limit_minutes;
    stunt_rules.score_limit = options.stunt_score_limit;
    unk_80140AD8 = options.unk_24;
    battle_rules.win_type = options.battle_win_type;
    battle_rules.time_limit_minutes = options.battle_time_limit_minutes;
    battle_rules_80142510.kill_limit = options.battle_kill_limit;
    tail_lock = 0;
    old_trans_flag = 0;
    cheats_8013FECC.cone_mines = 0;
    cheats_8013FECC.car_mines = 0;
    cheats.track_orientation_value = 0;
    mirror_a = 0;
    cheats_8013FECC.auto_abort = 0;
    human_nocrash = 0;
    unk_80140418 = 0;
    scenery_off.scenery_disabled = 0;
    no_brake = 0;
    unk_80142DB0 = 0;
    cheats_80143F1C.mass = 0;
    unk_8017A634 = 0;
    cheats.battle_paint_shop_value = cheat_allcars = cheat_alltracks = cheat_allparts = 0;
    cheats_801427A1.super_speed = 0;
    unk_801407B0 = 0;
    unk_801613AB = 0;
    unk_801407D0 = 0;
    padkind[0] = 0;
    unk_80146181 = 0;
    unk_80146182 = 0;
    unk_80146183 = 0;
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
