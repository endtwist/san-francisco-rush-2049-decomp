/*
 * race_prepare_step — race start step: sets up the race and starts the countdown.
 *
 * Called with arg1 != 0 it only clears the latch 0x801146F4 and returns 0.
 * On the first call (latch clear) it begins state init and, when debug_flags
 * bit 25 marks a restart, resets each player's race records, rebuilds the two
 * order tables (0x801527D8 and 0x80152808), resets view tables and the race
 * cars, calls race_hud_and_hint_update and returns 1. Otherwise it resets the
 * viewport, HUD and lap state, then sets one full-screen view per player
 * (split_views_setup_2p_narrow, 1 view in mode 2), loads the track state through
 * 0x800BB9B0 (returns 0 while it is not ready), sets fog per view, resets the
 * cars, music and HUD, and for modes 6 and 4 clears the extra battle and
 * stunt state. Returns 1 when the step completed. The name is wrong: it
 * flushes no display list.
 *
 * Native: the latch is unk_801146F4, the game state word gstate, the order tables rr_list / ai_list (rr_count is the word whose upper half is
 * the original's halfword count, as in munge_gLink_data), the player records players[] with the car slot as their first byte (raw_0), the fog colours
 * the rows of battle_state.fog indexed by the track slot old_trans_flag, the field of view scale (the float of the record one past the
 * last car) unk_80154188.unk_0_f32, and the battle and stunt state of modes 6 and 4 the named blocks cleared below. The ROM memset
 * (0x80002790) is the C memset on those blocks. The callees are called directly; the two queue operations to the sound thread are platform calls.
 *
 * dc-inline: 0x80002790   (memset: the native code clears the blocks directly)
 *
 * ROM: 0x800FB2C8 (2356 bytes)
 
 *
 * dc-direct: 0x80091B00=audio/snd_cmd_alloc.c, 0x800A5488=hud/hud_obj_pool_init.c, 0x800A5A40=camera/viewport_fullscreen_set.c, 0x800A6BE4=physics/split_views_setup_2p_narrow.c, 0x800A7480=camera/view_fog_set.c, 0x800AB18C=camera/view_fog_update.c, 0x800B1B48=audio/car_models_quads_create.c, 0x800B200C=audio/car_model_appearance_set.c, 0x800B6138=objects/controller_and_player_input_clear.c, 0x800BDAA8=camera/tex_anim_init.c, 0x800C9BE0=modes/init_state_begin.c, 0x800D6530=audio/snd_listeners_init.c, 0x800E543C=race/race_car_reset.c, 0x800EC914=race/munge_gLink_data.c, 0x800F0100=physics/race_hud_and_hint_update.c, 0x800F7EB0=race/race_lap_state_reset.c, 0x800FADE0=camera/init_view.c, 0x800FAEE4=camera/view_float_tables_reset.c, 0x800FAF6C=camera/race_slot_configs_assign.c, 0x800FB234=boot/sfx_flag_set_effects_volume.c, 0x8038CA24=battle/battle_player_reset.c
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "race/native_bound.h"
#include "native/profile_types.h"
#include "native/nat_thunk.h"
#include "rom_calls.h"
#undef race_car_reset            /* the converted function, called directly */
#undef race_slot_configs_assign
#undef view_float_tables_reset
#undef viewport_fullscreen_set
#undef hud_obj_pool_init
#undef race_lap_state_reset
#undef split_views_setup_2p_narrow
#undef view_fog_set
#undef view_fog_update
#undef init_view
#undef controller_and_player_input_clear

SndCmdSlot * pp_snd_cmd_alloc(void);
void pp_init_state_begin(const ProfileOwner *owner);
void race_load_slots_reset(void);
void race_load_ghosts(void);
void race_init(void);
void battle_player_reset(s32 player);
void b_803908D0_battle_init(void);
void race_car_reset(s32 action, s32 index);
s32 race_load_venue(s32 idx, s32 async, s32 quiet);
void pp_sfx_flag_set_effects_volume(s32 flag);
void pp_car_model_appearance_set(s16 player, u8 mode, s32 apply);
void race_slot_configs_assign(void);
void view_float_tables_reset(void);
void pp_race_hud_and_hint_update(void);
void viewport_fullscreen_set(void);
void hud_obj_pool_init(void);
void pp_munge_gLink_data(void);
void race_lap_state_reset(void);
s32 split_views_setup_2p_narrow(s32 players);
void pp_tex_anim_init(void);
void view_fog_set(s16 near_clip, s16 far_clip, s8 red, s8 green, u8 blue, u8 alpha, s32 view);
void view_fog_update(s32 index, const f32 *pos);
void pp_car_models_quads_create(void);
void init_view(void);
void controller_and_player_input_clear(void);
void pp_snd_listeners_init(void);

#define current_player unk_801543D4  /* the player whose profile the race options are written to (4 and above: none) */
#define LATCH unk_801146F4         /* 0x801146F4: the first call of the step has run */
#define FIELD_OF_VIEW unk_80154188.unk_0_f32
#define RESTART 0x02000000u        /* gstate bit 25: first frame of a restart */
#define DEMO 8u                    /* gstate bit 3 */

/* 0x80152768 is a s16 count in the game, the model keeps the word as s32: the s16 is its upper half (big-endian word). */
static s16 hi16_get(s32 word)
{
    return (s16)((u32)word >> 16);
}

static void hi16_set(s32 *word, s16 v)
{
    *word = (s32)(((u32)*word & 0xFFFFu) | ((u32)(u16)v << 16));
}

/* appends car to the round-robin list and to the list of the drones */
static void order_push(s32 car)
{
    s16 n = hi16_get(rr_count);
    s16 a;

    rr_list[nb_idx(n, 8)] = (s16)car;
    a = ai_count;
    hi16_set(&rr_count, (s16)(n + 1));
    ai_list[nb_idx(a, 8)].car_index_0 = (s16)car;
    ai_count = (s16)(a + 1);
}

/* posts a command block of the given kind to the sound thread's queue */
static void post_status(u8 kind)
{
    SndCmdSlot *msg;

    rom_osRecvMesg(0x80142728u, 0, 1);
    msg = pp_snd_cmd_alloc();
    msg->kind = kind;
    rom_osSendMesg(0x80142728u, 0, 0);
    rom_osSendMesg(0x801427A8u, nat_map_n64(msg), 0);
}

s32 pp_race_prepare_step(s32 arg0, s32 arg1)
{
    s32 i;

    if (arg1 != 0) {
        LATCH = 0;
        return 0;
    }
    if (LATCH == 0) {
        u32 state;

        LATCH = 1;
        pp_init_state_begin(current_player < 4 ? nat_profile_owner_view(nat_map_n64(players[current_player].handle_48)) : NULL);
        state = gstate;
        pp_sfx_flag_set_effects_volume((state & DEMO) ? 0 : (state & RESTART) == 0);
        state = gstate;
        if (state & RESTART) {
            /* first frame of a restart: rebuild the records and the order tables, reset the cars */
            s16 first;

            ai_count = 0;
            first = ai_count;
            hi16_set(&rr_count, first);
            local_player_count = first;
            for (i = 0; i < num_humans; i++) {
                s32 slot = players[nb_idx(i, 4)].raw_0;
                Car *car = &cars[nb_idx(slot, 6)];
                CarData *data = &game_car[slot];

                slots[nb_idx(slot, 14)].kind_7 = (u8)(slots[slot].kind_7 - 6);
                data->pl_excluded = 0;
                data->place_locked_EF = 0;
                data->pl_input = NULL;
                car->kind = 1;
                car->s7CA = 1;
                car->autotrans = 1;
                car->flags = 0;
                data->flags_E8 = 0;
                pp_car_model_appearance_set((s16)slot, car->car_type, 1);
                order_push(i);
            }
            for (; i < num_cars; i++) {
                Car *car = &cars[nb_idx(i, 6)];
                CarData *data = &game_car[i];

                data->pl_excluded = 0;
                data->place_locked_EF = 0;
                data->flags_E8 = 0;
                car->flags = 0;
                pp_car_model_appearance_set((s16)i, car->car_type, 1);
                order_push(i);
            }
            ai_sched_row = ai_count;
            track_801527A4.sched_row = ai_sched_row;
            ai_sched_col = -1;
            track_801527A4.ai_cursor = 0;
            race_slot_configs_assign();
            race_over_b = 0;
            laps_left = (s8)total_laps;
            view_float_tables_reset();
            race_over.unk_0_0 = 0;
            gRaceControlByte = 0;
            force_scale = unk_801247F0;
            for (i = 0; i < num_cars; i++)
                race_car_reset(0, cars[nb_idx(i, 6)].slot_7C6);
            pp_race_hud_and_hint_update();
            LATCH = 0;
            return 1;
        }
        FIELD_OF_VIEW = 90.0f;
        if ((state & DEMO) == 0)
            post_status(1);
        if (no_hud != 0) {
            scene_node_count = 0;
            unk_80156CBC.unk_24 = 0;
            ui_801613AC.sprite_count = 0;
            xform_count = 0;
            prim_pool.count = 0;
            scene.root = -1;
            viewport_fullscreen_set();
            scene_801613B8.view_scale = 1.0f;
            unk_80140618 = 0;
            viewport_ptr = &default_view;
            hud_obj_pool_init();
        } else if ((gstate & DEMO) == 0) {
            race_load_slots_reset();
        }
        pp_munge_gLink_data();
        race_load_ghosts();
        race_lap_state_reset();
    }
    /* countdown start */
    if (old_trans_flag < 0x13)
        old_trans_flag = track_index;
    if ((gstate & DEMO) == 0) {
        FIELD_OF_VIEW = 90.0f;
        viewport_fullscreen_set();
        nplayers = (game_mode == 2) ? 1 : num_humans;
        split_views_setup_2p_narrow((s32)nplayers);
    }
    if (no_hud != 0) {
        repeat[4].buttons &= 0x00FFFFFFu;
        (void)race_load_venue(track_index, 0, 1);
    } else if (race_load_venue(track_index, 1, 0) == 0) {
        return 0;
    }
    pp_tex_anim_init();
    no_hud = 0;
    for (i = 0; i < nplayers; i++) {
        FogColor *fog = &NAT_AT(battle_state.fog, old_trans_flag);

        view_fog_set(1000, 999, fog->r, fog->g, fog->b, 0xFF, i);
        view_fog_update(i, views[nb_idx(i, 4)].pos_24);
    }
    if ((gstate & DEMO) == 0)
        post_status(7);
    race_over_b = 0;
    laps_left = (s8)total_laps;
    race_init();
    for (i = 0; i < 6; i++)
        arr_801439F8[i] = 0;
    view_float_tables_reset();
    race_over.unk_0_0 = 0;
    gRaceControlByte = 0;
    over2 = 0;
    force_scale = NAT_AT(arr_801202F8, unk_8015439C.unk_2C) * unk_801247F4;
    for (i = 0; i < num_cars; i++) {
        s16 slot = cars[nb_idx(i, 6)].slot_7C6;
        u8 kind = NAT_AT(slots, slot).kind_7;

        if (kind == 0 || kind == 6)
            race_car_reset(0, slot);
    }
    pp_car_models_quads_create();
    init_view();
    if (arg0 != 0)
        pp_race_hud_and_hint_update();
    for (i = 0; i < num_humans; i++) {
        players[nb_idx(i, 4)].count = 0;
        game_car[i].pl_health = 800;
        game_car[i].pl_3a3 = 0;
        game_car[i].pl_refire_time = 0.0f;
        if (game_mode == 6)
            battle_player_reset((s16)i);
        battle_state.match_point_sfx_played = 0;
    }
    if ((gstate & DEMO) == 0)
        controller_and_player_input_clear();
    pp_snd_listeners_init();
    if (game_mode == 6) {
        memset(score_grid, 0, sizeof score_grid);
        memset(team_kills, 0, sizeof team_kills);
        b_803908D0_battle_init();
    }
    if (game_mode == 4) {
        memset(stunt_scores, 0, sizeof stunt_scores);
        for (i = 0; i < 4; i++) {
            memset(&stunt_tricks[i], 0, sizeof stunt_tricks[i]);
            stunt_tricks[i].flags_0 |= 0x15000000;
        }
        ltimer = 0.0f;
        roundover = 0;
    }
    if ((gstate & DEMO) == 0)
        rumble.enabled = 1;
    mirror_a = (s8)cheats.track_orientation_value;
    LATCH = 0;
    return 1;
}

PPRet pp_thunk_race_prepare_step(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_race_prepare_step((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_race_prepare_step = { "race_prepare_step", 0x800FB2C8u, "ii", 'i', 32, pp_thunk_race_prepare_step, 'o' };
