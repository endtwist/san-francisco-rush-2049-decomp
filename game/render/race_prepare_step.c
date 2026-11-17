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
    s32 a0 = LH(0x8015274Cu);
    SH(0x80152768u, v1 + 1);
    SH(0x80152808u + (u32)a0 * 2u, s1);
    SH(0x8015274Cu, a0 + 1);
}

static void post_status(u32 code)
{
    pp_call_v(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(1));
    u32 m = pp_call_i(0x80091B00u, "", "snd_cmd_alloc", 0);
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
        u32 v0 = FLAGS();
        s32 w = (v0 & 8) ? 0 : (v0 & 0x02000000u) == 0;
        pp_call_v(0x800FB234u, "i", "sfx_flag_set_effects_volume", 1, pp_ai((u32)w));
        v0 = FLAGS();
        if (v0 & 0x02000000u) {
            /* first frame of a restart: rebuild records and order tables, load the track */
            SH(0x8015274Cu, 0);
            s32 v1 = LH(0x8015274Cu);
            SH(0x80152768u, v1);
            SH(0x80153FD2u, v1);
            s1 = 0;
            s0 = 0x8014A118u;
            if (LH(0x8014A108u) > 0) {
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
                    pp_call_v(0x800B200Cu, "iii", "car_model_appearance_set", 3, pp_ai((u32)(s32)(s16)slot),
                              pp_ai(LBU(pv + 8)), pp_ai(1));
                    order_push(s1);
                    s1++;
                    s0 += 0x4C;
                } while (s1 < LH(0x8014A108u));
            }
            if (s1 < LB(0x80152744u)) {
                u32 pv = 0x8014A250u + (u32)s1 * 0x808u;
                u32 rv = 0x80152818u + (u32)s1 * 0x3B8u;
                do {
                    SB(rv + 0x359, 0);
                    SB(rv + 0xEF, 0);
                    SW(rv + 0xE8, 0);
                    SW(pv + 0x7D4, 0);
                    pp_call_v(0x800B200Cu, "iii", "car_model_appearance_set", 3, pp_ai((u32)(s32)(s16)s1),
                              pp_ai(LBU(pv + 8)), pp_ai(1));
                    order_push(s1);
                    s1++;
                    pv += 0x808;
                    rv += 0x3B8;
                } while (s1 < LB(0x80152744u));
            }
            SH(0x80153E84u, LH(0x8015274Cu));
            SH(0x80153F08u, LH(0x80153E84u));
            SH(0x80153F24u, -1);
            SH(0x80153F40u, 0);
            CALL0(0x800FAF6Cu, "race_slot_configs_assign");
            SB(0x80152718u, 0);
            SB(0x80152014u, LH(0x80152734u));
            CALL0(0x800FAEE4u, "view_float_tables_reset");
            SB(0x8013FECBu, 0);
            SB(0x80142699u, 0);
            pp_st_f32(0x80142764u, pp_ld_f32(0x801247F0u));
            s1 = 0;
            if (LB(0x80152744u) > 0) {
                s0 = 0x8014A250u;
                do {
                    pp_call_v(0x800E543Cu, "ii", "race_car_reset", 2, pp_ai(0), pp_ai((u32)(s32)LH(s0 + 0x7C6)));
                    s1++;
                    s0 += 0x808;
                } while (s1 < LB(0x80152744u));
            }
            CALL0(0x800F0100u, "race_hud_and_hint_update");
            SB(0x801146F4u, 0);
            return 1;
        }
        pp_st_f32(0x80154188u, 90.0f);
        if ((v0 & 8) == 0)
            post_status(1);
        if (LB(0x80114650u) != 0) {
            SW(0x80156990u, 0);
            SW(0x80156CE0u, 0);
            SW(0x801613ACu, 0);
            SW(0x80156BACu, 0);
            SW(0x801613B4u, 0);
            SH(0x8015B254u, -1);
            CALL0(0x800A5A40u, "viewport_fullscreen_set");
            pp_st_f32(0x801613B8u, 1.0f);
            SH(0x80140618u, 0);
            SW(0x801406B8u, 0x8011EA18u);
            CALL0(0x800A5488u, "hud_obj_pool_init");
        } else if ((FLAGS() & 8) == 0) {
            CALL0(0x800A5BB8u, "race_load_slots_reset");
        }
        CALL0(0x800EC914u, "munge_gLink_data");
        CALL0(0x800F6AB8u, "props_render");
        CALL0(0x800F7EB0u, "race_lap_state_reset");
    }
    /* countdown start */
    if (LB(0x801427A0u) < 0x13)
        SB(0x801427A0u, LB(0x8014978Cu));
    if ((FLAGS() & 8) == 0) {
        pp_st_f32(0x80154188u, 90.0f);
        CALL0(0x800A5A40u, "viewport_fullscreen_set");
        if ((s32)LW(0x8014A110u) == 2) SH(0x80151AD0u, 1);
        else SH(0x80151AD0u, LH(0x8014A108u));
        pp_call_v(0x800A6BE4u, "i", "split_views_setup_2p_narrow", 1, pp_ai((u32)(s32)LH(0x80151AD0u)));
    }
    {
        s32 a0 = LB(0x8014978Cu);
        if (LB(0x80114650u) != 0) {
            SB(0x80143A10u, 0);
            pp_call_v(0x800BB9B0u, "iii", "func_800BB9B0", 3, pp_ai((u32)a0), pp_ai(0), pp_ai(1));
        } else if (pp_call_i(0x800BB9B0u, "iii", "func_800BB9B0", 3, pp_ai((u32)a0), pp_ai(1), pp_ai(0)) == 0) {
            return 0;
        }
    }
    CALL0(0x800BDAA8u, "tex_anim_init");
    SB(0x80114650u, 0);
    s1 = 0;
    if (LH(0x80151AD0u) > 0) {
        s0 = 0x80150B94u;
        do {
            u32 c = 0x80114658u + (u32)(s32)LB(0x801427A0u) * 3u;
            pp_call_v(0x800A7480u, "iiiiiii", "view_fog_set", 7, pp_ai(1000), pp_ai(999), pp_ai(LBU(c)),
                      pp_ai(LBU(c + 1)), pp_ai(LBU(c + 2)), pp_ai(0xFF), pp_ai((u32)s1));
            pp_call_v(0x800AB18Cu, "ii", "view_fog_update", 2, pp_ai((u32)s1), pp_ai(s0));
            s1++;
            s0 += 0x98;
        } while (s1 < LH(0x80151AD0u));
    }
    if ((FLAGS() & 8) == 0)
        post_status(7);
    SB(0x80152718u, 0);
    SB(0x80152014u, LH(0x80152734u));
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
        pp_st_f32(0x80142764u, f8);
    }
    s1 = 0;
    {
        s32 n = LB(0x80152744u);
        if (n > 0) {
            s0 = 0x8014A250u;
            do {
                s32 v0 = LH(s0 + 0x7C6);
                u32 st = LBU(0x80153E8Fu + (u32)v0 * 8u);
                if (st == 0 || st == 6) {
                    pp_call_v(0x800E543Cu, "ii", "race_car_reset", 2, pp_ai(0), pp_ai((u32)v0));
                    n = LB(0x80152744u);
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
        s32 v1 = LH(0x8014A108u);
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
                    v1 = LH(0x8014A108u);
                }
                SB(0x80114654u, 0);
                s1++;
                s0 += 0x4C;
                rv += 0x3B8;
            } while (s1 < v1);
        }
    }
    if ((FLAGS() & 8) == 0)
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
            pp_st_f32(0x8016139Cu, 0.0f);
            SW(0x80152738u, 0);
        }
    }
    if ((FLAGS() & 8) == 0)
        SB(0x8011EAE4u, 1);
    SB(0x80151AD8u, LH(0x801164AAu));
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
