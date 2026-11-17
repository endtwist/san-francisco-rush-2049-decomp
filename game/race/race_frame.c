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
 */
#include "runtime/pp_rt.h"
#include "race/race.h"
#include <string.h>

static f32 bits_f32(u32 w) { f32 f; memcpy(&f, &w, 4); return f; }

#define G_MODE       0x8014A110u
#define G_NHUMANS    0x8014A108u   /* s16 local players */
#define G_PREC       0x80152818u
#define G_CARS       0x8014A250u
#define G_NCARS      0x80152744u   /* s8 */
#define G_STATE      0x801174B4u
#define G_PLAYERS    0x8014A118u   /* stride 0x4C */
#define G_MARKERS    0x80150B70u   /* stride 0x98 */
#define G_SFX_ON     0x8010FFC0u   /* s8 */
#define G_SLOTS      0x80153E88u   /* 8-byte slot records, +7 kind */
#define G_REPLAY     0x80152698u   /* u32[slot] replay slots */
#define G_CARFLAGS   0x801392D8u   /* u32[slot] */
#define G_NO_HUD     0x80114650u   /* s8 */

/* 0x800EC0DC */
void race_frame_players(void)
{
    pp_call_v(0x800E847Cu, "", "update_game_data", 0);
    if (pp_ld_s32(G_MODE) == 2 && pp_ld_s16(G_NHUMANS) >= 2) {
        u32 rec = G_PREC + 0x3B8u;
        for (s32 i = 1; i < pp_ld_s16(G_NHUMANS); i++, rec += 0x3B8u)
            pp_call_v(0x8008D6FCu, "iii", "scene_node_pose_set", 3, pp_ai((u32)(s32)pp_ld_s16(rec + 0xF6)), pp_ai(rec + 8),
                      pp_ai(rec + 0x50));
    }
    pp_call_v(0x800EB90Cu, "", "CheckCameraView", 0);
}

/* 0x800FA9B4 */
void race_frame_update(void)
{
    PP_FRAME(fp, 0x10);
    const u32 slot_at = fp + 0x0A;           /* s16 slot (ROM sp+0xBA); its address goes to 0x800AF06C */

    pp_call_v(0x800EC0DCu, "", "race_frame_players", 0);
    s32 mode = pp_ld_s32(G_MODE);
    if (mode == 4) {
        pp_call_v(0x800C2BE0u, "", "camera_scene_manager", 0);
    } else if (mode == 6) {
        pp_call_v(0x8038FCE0u, "", "battle_8038FCE0", 0);
        pp_call_v(0x80390F60u, "", "battle_80390F60", 0);
    } else {
        if (mode == 5) pp_call_v(0x800D169Cu, "", "race_route_progress", 0);
        else pp_call_v(0x800F93A0u, "", "render_large_objects", 0);
        pp_call_v(0x800F8EC8u, "", "race_check_checkpoints", 0);
    }
    pp_call_v(0x800CADA4u, "", "car_effect_entities_update", 0);
    pp_call_v(0x800AEB54u, "", "func_800AEB54", 0);

    u32 rec = G_PREC, car = G_CARS;
    for (s32 i = 0; i < pp_ld_s8(G_NCARS); i++, rec += 0x3B8u, car += 0x808u) {
        pp_st_s16(slot_at, pp_ld_s16(car + 0x7C6));
        if (pp_ld_s8(rec + 0xED) < 0) {
            /* re-placed this frame (rec+0xED < 0) */
            s32 mk = pp_ld_s8(rec + 0x35C);
            if (!(pp_ld_u32(G_STATE) & 8)) {
                s32 sl = pp_ld_s16(slot_at);
                if (sl < pp_ld_s16(G_NHUMANS)) {
                    u32 c = G_PLAYERS + (u32)(sl * 0x4C) + 0x40;
                    pp_st_u16(c, (u16)(pp_ld_u16(c) + 1));   /* resets counter */
                }
            }
            if (mk >= 0) {
                u32 m = G_MARKERS + (u32)(mk * 0x98);
                s8 prev = pp_ld_s8(rec + 0x35D);
                f32 x = pp_ld_f32(m + 0x24), y = pp_ld_f32(m + 0x28), z = pp_ld_f32(m + 0x2C);
                pp_st_s8(rec + 0x35D, 4);
                pp_st_s8(rec + 0x35E, prev);
                pp_st_f32(m + 0x84, x); pp_st_f32(m + 0x88, y); pp_st_f32(m + 0x8C, z);
            }
            pp_call_v(0x800AF06Cu, "iifi", "blast_effect_spawn", 4, pp_ai(slot_at), pp_ai(1), pp_af(1.0f), pp_ai(0));
            pp_call_v(0x800D5524u, "i", "car_sounds_stop", 1, pp_ai(car));
            s32 m2;
            if (pp_ld_s8(car + 0x7CC) == 2) {
                m2 = pp_ld_s32(G_MODE);
                int quiet = 0;
                if (m2 == 2) {
                    u32 r = pp_ld_u32(G_REPLAY + (u32)(pp_ld_s16(car + 0x7C6) * 4));
                    if (r && pp_ld_s8(pp_ld_u32(pp_ld_u32(pp_ld_u32(r) + 0x28)) + 5) >= 0) quiet = 1;   /* replay playing */
                }
                if (!quiet && pp_ld_s8(G_SFX_ON) != 0) {
                    pp_call_v(0x80092360u, "iiii", "snd_play", 4, pp_ai(0x2D), pp_ai((u32)(s32)pp_ld_s16(car + 0x7C6)), pp_ai(1), pp_ai(1));
                    m2 = pp_ld_s32(G_MODE);
                }
            } else {
                s32 sl = pp_ld_s16(car + 0x7C6);
                if (pp_ld_s8(G_SFX_ON) != 0)
                    /* args 2..6 are f32 (o32: after the int first argument they travel in
                     * a1..a3 / the stack as raw words); the ROM loads a1 with the word
                     * 0x801141B0, passed through unchanged as its f32 bit pattern */
                    pp_call_v(0x800AED64u, "ifffffiiii", "voice_play_3d", 10, pp_ai(car + 0x22C), pp_af(bits_f32(0x801141B0u)),
                              pp_af(400.0f), pp_af(0.0f), pp_af(1.0f), pp_af(0.0f), pp_ai(0x2D), pp_ai((u32)sl),
                              pp_ai(0), pp_ai(0x80));
                m2 = pp_ld_s32(G_MODE);
            }
            if (m2 == 4) pp_call_v(0x800C3578u, "i", "stunt_abort", 1, pp_ai((u32)(s32)pp_ld_s16(slot_at)));
            pp_st_s8(rec + 0xED, 0);
        } else if (pp_ld_s8(rec + 0xED) > 0) {
            u32 w = G_CARFLAGS + (u32)(pp_ld_s16(slot_at) * 4);
            s32 mk = pp_ld_s8(rec + 0x35C);
            pp_st_u32(w, pp_ld_u32(w) & ~0x20u);
            if (mk >= 0) {
                pp_st_s8(rec + 0x35D, pp_ld_s8(rec + 0x35E));
                pp_call_v(0x800F8E90u, "i", "view_vec_clear", 1, pp_ai((u32)mk));
            }
            pp_st_s8(rec + 0xED, 0);
        }
        pp_call_v(0x800B0180u, "i", "car_effects_update", 1, pp_ai((u32)(s32)pp_ld_s16(slot_at)));
        u32 kind = pp_ld_u8(G_SLOTS + 7 + (u32)(pp_ld_s16(slot_at) * 8));
        if (kind == 0 || kind == 6) {
            if (pp_ld_s32(G_MODE) != 2 || pp_ld_s16(slot_at) == 0)
                pp_call_v(0x800BEAA0u, "i", "race_car_object_hit_test", 1, pp_ai((u32)(s32)pp_ld_s16(slot_at)));
        }
    }
    pp_call_v(0x800BD2C8u, "", "tex_anim_update", 0);
    pp_call_v(0x800CF69Cu, "", "race_car_reset_check", 0);
    if (pp_ld_s8(G_NO_HUD) == 0) pp_call_v(0x800F0100u, "", "race_hud_and_hint_update", 0);
}
