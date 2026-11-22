/*
 * race_frame — the per-frame race update and the per-player calls.
 *
 * race_frame_update runs the mode's own frame (stunt in mode 4, race_route_progress
 * in mode 5, the battle overlay in mode 6, otherwise the drone catch-up), then the
 * checkpoint check (not in modes 4 and 6), the camera update, the re-placement of
 * cars that were just respawned, and the car reset check.
 * race_frame_players runs the player update (race_player_update) for each local
 * player. In mode 2 it also calls 0x8008D6FC for each extra local player.
 *
 * ROM: 0x800EC0DC (180 bytes)  race_frame_players
 * ROM: 0x800FA9B4 (924 bytes)  race_frame_update
 * Native: the cars are cars[] (Car) and game_car[] (CarData), the viewports views[], the local players players[], the slot kinds slots[]. The slot
 * the original kept in its frame (the s16 whose address goes to blast_effect_spawn as the car index) is a local. The replay test follows the
 * ghost chain of the car's bind (ghost_binds[].slot -> entry -> image -> header) to the stream record's mode byte (GhostHeader.loaded).
 * race_player_update, update_game_data, scene_node_pose_set, blast_effect_spawn, car_sounds_stop, snd_play, voice_play_3d, stunt_abort,
 * view_vec_clear, car_effects_update, race_car_object_hit_test, car_effect_entities_update, tex_anim_update and race_hud_and_hint_update are
 * called directly. The battle overlay's frame and the callees that are not native yet (race_stunt_frame, race_route_progress,
 * race_check_checkpoints, race_frame_human_visibility, race_car_reset_check) stay registry calls.
 *
 * dc-direct: 0x8038FCE0=battle/battle_adapters.c, 0x80390F60=battle/battle_adapters.c, 0x800D169C=race/race_modes.c, 0x800F8EC8=race/race.c, 0x800AEB54=race/load_frame.c, 0x800CF69C=race/race_car_reset_check.c
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_ghost.h"
#include "rom_calls.h"
void race_stunt_frame(void);
#undef race_frame_players
#undef race_frame_update
#undef car_sounds_stop
#undef snd_play
#undef voice_play_3d
#undef view_vec_clear
#undef car_effects_update
#undef tex_anim_update
#undef stunt_abort
#undef car_effects_update
#undef race_car_object_hit_test
#undef race_hud_and_hint_update
#undef scene_node_pose_set
#undef race_car_reset_check

void race_frame_players(void);
void race_frame_update(void);
void race_player_update(void);
void race_route_progress(void);                 /* race/race_modes.c */
void race_check_checkpoints(void);              /* race/race.c */
void race_frame_human_visibility(void);         /* race/load_frame.c */
void race_car_reset_check(void);                /* race/race_car_reset_check.c */
void b_8038FCE0_battle_frame(void);             /* battle/src/battle_update.c */
void b_80390F60_pickups_frame(void);            /* battle/src/battle_main.c */
void race_drone_catchup(void);
void update_game_data(void);
void scene_node_pose_set(s16 node, const f32 *pos, const f32 *mat);
void pp_car_effect_entities_update(void);
void pp_blast_effect_spawn(const void *src, s32 attach, f32 level, s32 cue);
void pp_car_sounds_stop(Car *car);
u32 pp_snd_play(u32 index, u32 other, u32 value, u8 mode);
s32 pp_voice_play_3d(const f32 *pos, u32 a1, f32 volume, f32 a3, f32 x, f32 y, u32 index, u32 other, u32 value, u8 mode);
void pp_stunt_abort(s32 idx);
void view_vec_clear(s16 view);
void pp_car_effects_update(s16 player);
void pp_race_car_object_hit_test(s16 player);
void tex_anim_update(void);
void pp_race_hud_and_hint_update(void);

/* race_frame_players @ 0x800EC0DC */
void race_frame_players(void)
{
    s32 i;

    update_game_data();
    if (game_mode == 2 && num_humans >= 2) {
        for (i = 1; i < num_humans; i++) {
            CarData *rec = &NAT_AT(game_car, i);

            scene_node_pose_set(rec->pose_node, rec->pos, &rec->dr_uvs_tilt_00);
        }
    }
    race_player_update();
}

/* a replay is playing on the car's slot: its bind holds a stream record whose mode byte is not negative */
static int replay_playing(s32 slot)
{
    PakEntrySlot *bind = NAT_AT(ghost_binds, slot).slot;

    return bind != NULL && ghost_header(ghost_entry(bind))->loaded >= 0;
}

/* race_frame_update @ 0x800FA9B4 */
void race_frame_update(void)
{
    s32 mode;
    s32 i;

    race_frame_players();
    mode = game_mode;
    if (mode == 4) {
        race_stunt_frame();
    } else if (mode == 6) {
        b_8038FCE0_battle_frame();
        b_80390F60_pickups_frame();
    } else {
        if (mode == 5)
            race_route_progress();
        else
            race_drone_catchup();
        race_check_checkpoints();
    }
    pp_car_effect_entities_update();
    race_frame_human_visibility();

    for (i = 0; i < num_cars; i++) {
        Car *car = &NAT_AT(cars, i);
        CarData *rec = &NAT_AT(game_car, i);
        s16 slot = car->slot_7C6;

        if (rec->respawn_event < 0) {
            /* re-placed this frame */
            s32 view = rec->slot_35C;
            s32 quiet_mode;

            if (!(gstate & 8)) {
                if (slot < num_humans)
                    NAT_AT(players, slot).count = (u16)(NAT_AT(players, slot).count + 1);   /* resets counter */
            }
            if (view >= 0) {
                View *cam = &NAT_AT(views, view);
                s8 prev = rec->render_state;
                f32 x = cam->pos_24[0], y = cam->pos_24[1], z = cam->pos_24[2];

                rec->render_state = 4;
                rec->saved_render_state = prev;
                cam->v84_84[0] = x;
                cam->v84_84[1] = y;
                cam->v84_84[2] = z;
            }
            pp_blast_effect_spawn(&slot, 1, 1.0f, 0);
            pp_car_sounds_stop(car);
            if (car->kind == 2) {
                int quiet = 0;

                quiet_mode = game_mode;
                if (quiet_mode == 2 && replay_playing(car->slot_7C6))
                    quiet = 1;
                if (!quiet && sfx_enable.unk_0 != 0) {
                    pp_snd_play(0x2D, (u32)(s32)car->slot_7C6, 1, 1);
                    quiet_mode = game_mode;
                }
            } else {
                s32 sl = car->slot_7C6;

                if (sfx_enable.unk_0 != 0)
                    /* the second operand is an int the callee never reads; the arguments 3 to 6 are floats */
                    pp_voice_play_3d(car->RWR, nat_map_n64(&unk_801141B0), 400.0f, 0.0f, 1.0f, 0.0f, 0x2D, (u32)sl, 0, 0x80);
                quiet_mode = game_mode;
            }
            if (quiet_mode == 4)
                pp_stunt_abort((s32)slot);
            rec->respawn_event = 0;
        } else if (rec->respawn_event > 0) {
            s32 view = rec->slot_35C;

            NAT_AT(carflags, slot).flags &= ~0x20u;
            if (view >= 0) {
                rec->render_state = rec->saved_render_state;
                view_vec_clear((s16)view);
            }
            rec->respawn_event = 0;
        }
        pp_car_effects_update(slot);
        {
            u32 kind = NAT_AT(slots, slot).kind_7;

            if (kind == 0 || kind == 6) {
                if (game_mode != 2 || slot == 0)
                    pp_race_car_object_hit_test(slot);
            }
        }
    }
    tex_anim_update();
    race_car_reset_check();
    if (no_hud == 0)
        pp_race_hud_and_hint_update();
}

PPRet pp_thunk_race_frame_players(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    race_frame_players();
    return r;
}
const PPPortInfo pp_info_race_frame_players = { "race_frame_players", 0x800EC0DCu, "", 'v', 32, pp_thunk_race_frame_players, 'h' };

PPRet pp_thunk_race_frame_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    race_frame_update();
    return r;
}
const PPPortInfo pp_info_race_frame_update = { "race_frame_update", 0x800FA9B4u, "", 'v', 32, pp_thunk_race_frame_update, 'h' };
