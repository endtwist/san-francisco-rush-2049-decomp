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
 * ROM: 0x800FB2C8 (2356 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"
#include "records.h"

#define LB(a)  pp_ld_s8(a)
#define LBU(a) pp_ld_u8(a)
#define LH(a)  pp_ld_s16(a)
#define LW(a)  pp_ld_u32(a)
#define SB(a, v) pp_st_u8((a), (u8)(v))
#define SH(a, v) pp_st_u16((a), (u16)(v))
#define SW(a, v) pp_st_u32((a), (u32)(v))
#define CALL0(addr, nm) pp_call_v(addr, "", nm, 0)
#define FLAGS() LW(0x801174B4u)

static void order_push(s32 s1)
{
    s32 v1 = LH(0x80152768u);
    SH(0x801527D8u + (u32)v1 * 2u, s1);
    s32 a0 = LD(ai_count);
    SH(0x80152768u, v1 + 1);
    SH(0x80152808u + (u32)a0 * 2u, s1);
    SH(0x8015274Cu, a0 + 1);
}

static void post_status(u32 code)
{
    pp_call_v(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(1));
    u32 m = snd_cmd_alloc();
    SB(m + 2, code);
    pp_call_v(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(0));
    pp_call_v(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801427A8u), pp_ai(m), pp_ai(0));
}

static void memset_rom(u32 dst, u32 n)
{
    pp_call_v(0x80002790u, "iii", "memset", 3, pp_ai(dst), pp_ai(0), pp_ai(n));
}

s32 pp_race_prepare_step(s32 arg0, s32 arg1)
{
    s32 s1;
    u32 s0;
    if (arg1 != 0) {
        SB(0x801146F4u, 0);
        return 0;
    }
    if (LB(0x801146F4u) == 0) {
        SB(0x801146F4u, 1);
        CALL0(0x800C9BE0u, "init_state_begin");
        u32 v0 = LD(g_gstate);
        s32 w = (v0 & 8) ? 0 : (v0 & 0x02000000u) == 0;
        sfx_flag_set_effects_volume(w);
        v0 = LD(g_gstate);
        if (v0 & 0x02000000u) {
            /* first frame of a restart: rebuild records and order tables, load the track */
            SH(0x8015274Cu, 0);
            s32 v1 = LD(ai_count);
            SH(0x80152768u, v1);
            SH(0x80153FD2u, v1);
            s1 = 0;
            s0 = 0x8014A118u;
            if (LD(g_num_humans) > 0) {
                do {
                    u32 slot = LBU(s0);
                    u32 t0 = 0x80153E88u + slot * 8u;
                    SB(t0 + 7, LBU(t0 + 7) - 6);
                    u32 a3 = 0x80152818u + slot * 0x3B8u;
                    u32 pv = 0x8014A250u + slot * 0x808u;
                    SB(a3 + 0x359, 0);
                    SB(a3 + 0xEF, 0);
                    SW(a3 + 0x380, 0);
                    SB(pv + 0x7CC, 1);
                    SH(pv + 0x7CA, 1);
                    SB(pv + 0xA, 1);
                    SW(pv + 0x7D4, 0);
                    SW(a3 + 0xE8, 0);
                    car_model_appearance_set((s32)(s16)slot, LBU(pv + 8), 1);
                    order_push(s1);
                    s1++;
                    s0 += 0x4C;
                } while (s1 < LD(g_num_humans));
            }
            if (s1 < LD(g_num_cars)) {
                u32 pv = 0x8014A250u + (u32)s1 * 0x808u;
                u32 rv = 0x80152818u + (u32)s1 * 0x3B8u;
                do {
                    SB(rv + 0x359, 0);
                    SB(rv + 0xEF, 0);
                    SW(rv + 0xE8, 0);
                    SW(pv + 0x7D4, 0);
                    car_model_appearance_set((s32)(s16)s1, LBU(pv + 8), 1);
                    order_push(s1);
                    s1++;
                    pv += 0x808;
                    rv += 0x3B8;
                } while (s1 < LD(g_num_cars));
            }
            SH(0x80153E84u, LD(ai_count));
            SH(0x80153F08u, LH(0x80153E84u));
            SH(0x80153F24u, -1);
            SH(0x80153F40u, 0);
            CALL0(0x800FAF6Cu, "race_slot_configs_assign");
            SB(0x80152718u, 0);
            SB(0x80152014u, LD(total_laps));
            CALL0(0x800FAEE4u, "view_float_tables_reset");
            SB(0x8013FECBu, 0);
            SB(0x80142699u, 0);
            ST(g_force_scale, pp_ld_f32(0x801247F0u));
            s1 = 0;
            if (LD(g_num_cars) > 0) {
                s0 = 0x8014A250u;
                do {
                    rom_race_car_reset(0, (s32)LH(s0 + 0x7C6));
                    s1++;
                    s0 += 0x808;
                } while (s1 < LD(g_num_cars));
            }
            CALL0(0x800F0100u, "race_hud_and_hint_update");
            SB(0x801146F4u, 0);
            return 1;
        }
        ST(game_car, 6, nav_seg_len, 90.0f);
        if ((v0 & 8) == 0)
            post_status(1);
        if (LD(g_no_hud) != 0) {
            SW(0x80156990u, 0);
            SW(0x80156CE0u, 0);
            SW(0x801613ACu, 0);
            SW(0x80156BACu, 0);
            SW(0x801613B4u, 0);
            SH(0x8015B254u, -1);
            CALL0(0x800A5A40u, "viewport_fullscreen_set");
            ST(g_scene.view_scale, 1.0f);
            SH(0x80140618u, 0);
            SW(0x801406B8u, 0x8011EA18u);
            CALL0(0x800A5488u, "hud_obj_pool_init");
        } else if ((LD(g_gstate) & 8) == 0) {
            CALL0(0x800A5BB8u, "race_load_slots_reset");
        }
        CALL0(0x800EC914u, "munge_gLink_data");
        CALL0(0x800F6AB8u, "props_render");
        CALL0(0x800F7EB0u, "race_lap_state_reset");
    }
    /* countdown start */
    if (LD(old_trans, 4, unlocked) < 0x13)
        SB(0x801427A0u, LD(g_track_index));
    if ((LD(g_gstate) & 8) == 0) {
        ST(game_car, 6, nav_seg_len, 90.0f);
        CALL0(0x800A5A40u, "viewport_fullscreen_set");
        if ((s32)LW(0x8014A110u) == 2) SH(0x80151AD0u, 1);
        else SH(0x80151AD0u, LD(g_num_humans));
        pp_call_v(0x800A6BE4u, "i", "split_views_setup_2p_narrow", 1, pp_ai((u32)(s32)LD(g_nplayers)));
    }
    {
        s32 a0 = LD(g_track_index);
        if (LD(g_no_hud) != 0) {
            SB(0x80143A10u, 0);
            pp_call_v(0x800BB9B0u, "iii", "func_800BB9B0", 3, pp_ai((u32)a0), pp_ai(0), pp_ai(1));
        } else if (rom_race_load_venue(a0, 1, 0) == 0) {
            return 0;
        }
    }
    CALL0(0x800BDAA8u, "tex_anim_init");
    SB(0x80114650u, 0);
    s1 = 0;
    if (LD(g_nplayers) > 0) {
        s0 = 0x80150B94u;
        do {
            u32 c = 0x80114658u + (u32)(s32)LD(old_trans, 4, unlocked) * 3u;
            view_fog_set(1000, 999, LDR(battle_state_4, c, color_r), LDR(battle_state_4, c, color_g), LDR(battle_state_4, c, color_b), 0xFF, s1);
            view_fog_update(s1, s0);
            s1++;
            s0 += 0x98;
        } while (s1 < LD(g_nplayers));
    }
    if ((LD(g_gstate) & 8) == 0)
        post_status(7);
    SB(0x80152718u, 0);
    SB(0x80152014u, LD(total_laps));
    CALL0(0x800EC2F8u, "world_physics_tick");
    {
        u32 p;
        for (p = 0x801439F8u; p < 0x801439FEu; p++) SB(p, 0);
    }
    CALL0(0x800FAEE4u, "view_float_tables_reset");
    SB(0x8013FECBu, 0);
    {
        s32 t6 = LB(0x801543C8u);
        SB(0x80142699u, 0);
        SB(0x80142690u, 0);
        f32 f8 = pp_ld_f32(0x801202F8u + (u32)t6 * 4u) * pp_ld_f32(0x801247F4u);
        ST(g_force_scale, f8);
    }
    s1 = 0;
    {
        s32 n = LD(g_num_cars);
        if (n > 0) {
            s0 = 0x8014A250u;
            do {
                s32 v0 = LH(s0 + 0x7C6);
                u32 st = LD(slots, v0, kind);
                if (st == 0 || st == 6) {
                    rom_race_car_reset(0, v0);
                    n = LD(g_num_cars);
                }
                s1++;
                s0 += 0x808;
            } while (s1 < n);
            s1 = 0;
        }
    }
    CALL0(0x800B1B48u, "car_models_quads_create");
    CALL0(0x800FADE0u, "init_view");
    if (arg0 != 0)
        CALL0(0x800F0100u, "race_hud_and_hint_update");
    {
        s32 v1 = LD(g_num_humans);
        s0 = 0x8014A118u;
        if (v1 > 0) {
            u32 rv = 0x80152818u;
            do {
                SH(s0 + 0x40, 0);
                SH(rv + 0x386, 800);
                SB(rv + 0x3A3, 0);
                pp_st_f32(rv + 0x3AC, 0.0f);
                if ((s32)LW(0x8014A110u) == 6) {
                    pp_call_v(0x8038CA24u, "i", "ovl_8038CA24", 1, pp_ai((u32)(s32)(s16)s1));
                    v1 = LD(g_num_humans);
                }
                SB(0x80114654u, 0);
                s1++;
                s0 += 0x4C;
                rv += 0x3B8;
            } while (s1 < v1);
        }
    }
    if ((LD(g_gstate) & 8) == 0)
        CALL0(0x800B6138u, "controller_and_player_input_clear");
    CALL0(0x800D6530u, "snd_listeners_init");
    {
        s32 mode = (s32)LW(0x8014A110u);
        if (mode == 6) {
            memset_rom(0x80149428u, 0x10);
            memset_rom(0x8015256Cu, 4);
            CALL0(0x803908D0u, "ovl_803908D0");
            mode = (s32)LW(0x8014A110u);
        }
        if (mode == 4) {
            u32 a0;
            memset_rom(0x80152038u, 0x1E0);
            for (a0 = 0x801569B8u; a0 != 0x80156BA8u; a0 += 0x7C) {
                memset_rom(a0, 0x7C);
                SW(a0, LW(a0) | 0x15000000u);
            }
            ST(ltimer, 0.0f);
            SW(0x80152738u, 0);
        }
    }
    if ((LD(g_gstate) & 8) == 0)
        SB(0x8011EAE4u, 1);
    SB(0x80151AD8u, LD(g_cheats.track_orientation_value));
    SB(0x801146F4u, 0);
    return 1;
}

PPRet pp_thunk_race_prepare_step(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_race_prepare_step((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_race_prepare_step = { "race_prepare_step", 0x800FB2C8u, "ii", 'i', 32, pp_thunk_race_prepare_step, 'o' };
