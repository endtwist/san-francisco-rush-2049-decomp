/* cases.c — differential validation cases for gamecore/battle.
 * Dumps (fixtures/ *.bin.gz) are real mupen64plus RDRAM captures:
 *   battle_start : 2P battle, Battle 1 arena, just after spawn (gm 0x8014A110 = 6)
 *   battle_kN    : same session, P1 given weapon kind N (+0x384) and fired once
 *                  (Z) — the projectile record is live in the 0x8039A530 list
 *   race_t1      : 1P single race, Track 1 (doc 016 dump rdram_race2_true)
 * "edit:" in a setup = a documented state edit applied identically to REF and
 * CAND before the call, used to reach a branch the capture did not (e.g. armour).
 */
#include "cases.h"
#include "../src/battle.h"
#include "../src/bx_mem.h"
#include <stdio.h>
#include <string.h>
#include <zlib.h>

#define P0 0x80152818u
#define P1 (0x80152818u + 0x3B8u)

static void wr32(uint32_t a, uint32_t v) { WU32(a, v); }

/* ---------------- adapters (register args -> decompiled C) ---------------- */
static CandRet ad_CA24(MipsCpu *c) { b_8038CA24_player_battle_reset((s32)R32(c, 4)); return (CandRet){0, 0}; }
static CandRet ad_D1A8(MipsCpu *c) { (void)c; b_8038D1A8_init_fx_pools(); return (CandRet){0, 0}; }
static CandRet ad_D328(MipsCpu *c)
{   /* IPA: s1 res, s2, s3, s4 */
    u32 v = b_8038D328_fx_create((s32)R32(c, 17), R32(c, 18), R32(c, 19), (s32)R32(c, 20));
    return (CandRet){ v, 0 };
}
static CandRet ad_D3A4(MipsCpu *c) { b_8038D3A4_apply_damage(R32(c, 4), R32(c, 5), (s32)R32(c, 6)); return (CandRet){0, 0}; }
static CandRet ad_D798(MipsCpu *c)
{
    b_8038D798_radial_damage(R32(c, 4), R32(c, 5), (s32)R32(c, 6), u2f(R32(c, 7)),
                             (s32)cpu_stack_word(c, 0x10));
    return (CandRet){0, 0};
}
static CandRet ad_E088(MipsCpu *c) { b_8038E088_wrec_release_fx(R32(c, 17)); return (CandRet){0, 0}; }
static CandRet ad_91490(MipsCpu *c) { (void)c; b_80391490_counter_inc(); return (CandRet){0, 0}; }
static CandRet ad_914A8(MipsCpu *c) { (void)c; b_803914A8_counter_clear(); return (CandRet){0, 0}; }
static CandRet ad_914B4(MipsCpu *c) { b_803914B4_hit_event((s32)R32(c, 4), (s32)R32(c, 5), (s32)R32(c, 6)); return (CandRet){0, 0}; }

static CandRet ad_D054(MipsCpu *c) { return (CandRet){ b_8038D054_spawn_particle((s32)R32(c, 4), R32(c, 5), R32(c, 6)), 0 }; }
static CandRet ad_D200(MipsCpu *c) { b_8038D200_place_object(R32(c, 17), (s32)R32(c, 4)); return (CandRet){0, 0}; }
static CandRet ad_D498(MipsCpu *c) { b_8038D498_sonic_ring(R32(c, 18)); return (CandRet){0, 0}; }
static CandRet ad_DA78(MipsCpu *c) { return (CandRet){ b_8038DA78_sweep_hit(R32(c, 17), R32(c, 18)), 0 }; }
static CandRet ad_DDDC(MipsCpu *c) { b_8038DDDC_homing_steer(R32(c, 4)); return (CandRet){0, 0}; }
static CandRet ad_F568(MipsCpu *c) { b_8038F568_auto_aim(R32(c, 4)); return (CandRet){0, 0}; }
static CandRet ad_F938(MipsCpu *c) { b_8038F938_status_fx(R32(c, 18), R32(c, 19), (s32)R32(c, 21)); return (CandRet){0, 0}; }

static CandRet ad_E114(MipsCpu *c) { (void)c; b_8038E114_weapons_update(); return (CandRet){0, 0}; }

static CandRet ad_FCE0(MipsCpu *c) { (void)c; b_8038FCE0_battle_frame(); return (CandRet){0, 0}; }

static CandRet ad_CB20(MipsCpu *c) { (void)c; b_8038CB20(); return (CandRet){0, 0}; }

static CandRet ad_A8CC(MipsCpu *c) { (void)c; b_8038A8CC_scorch_reset(); return (CandRet){0, 0}; }
static CandRet ad_A95C(MipsCpu *c) { b_8038A95C_hud_release((s32)R32(c, 20)); return (CandRet){0, 0}; }
static CandRet ad_AA14(MipsCpu *c) { b_8038AA14_lock_release((s32)R32(c, 4)); return (CandRet){0, 0}; }
static CandRet ad_C910(MipsCpu *c) { b_8038C910_hud_attach((s32)R32(c, 4)); return (CandRet){0, 0}; }

static CandRet ad_908D0(MipsCpu *c) { (void)c; b_803908D0_battle_init(); return (CandRet){0, 0}; }
static CandRet ad_9244C(MipsCpu *c) { (void)c; b_8039244C_hud_teardown(); return (CandRet){0, 0}; }

static CandRet ad_D3C0(MipsCpu *c) { b_8010D3C0_pickup(R32(c, 4)); return (CandRet){0, 0}; }

static CandRet ad_C7F4(MipsCpu *c) { b_8010C7F4_mine_trigger(R32(c, 4)); return (CandRet){0, 0}; }

static CandRet ad_90D38(MipsCpu *c) { (void)c; b_80390D38_health_respawn(); return (CandRet){0, 0}; }
static CandRet ad_90B10(MipsCpu *c) { (void)c; b_80390B10_shield_respawn(); return (CandRet){0, 0}; }
static CandRet ad_90F60(MipsCpu *c) { (void)c; b_80390F60_pickups_frame(); return (CandRet){0, 0}; }

static CandRet ad_9133C(MipsCpu *c) { b_8039133C_pickup_setup((s32)R32(c, 4)); return (CandRet){0, 0}; }

static CandRet ad_93518(MipsCpu *c) { return (CandRet){ (uint32_t)b_80393518_ammo_hud(R32(c, 4)), 0 }; }

static CandRet ad_925D0(MipsCpu *c) { (void)c; b_803925D0_hud_setup(); return (CandRet){0, 0}; }

static CandRet ad_936A8(MipsCpu *c) { return (CandRet){ (uint32_t)b_803936A8_scoreboard_hud(R32(c, 4)), 0 }; }

/* ---------------- setups ---------------- */
static void s_none(MipsCpu *c) { (void)c; }
/* edit: dirty both effect pools (headers 0x80395EE8 / 0x80396B80 and their
 * node storage up to 0x80397C00) so the re-init done by 0x8038D1A8 is
 * observable (the captured dump already holds freshly initialised pools). */
static void s_d1a8_dirty(MipsCpu *c)
{
    uint32_t a;
    (void)c;
    for (a = 0x80395EE8u; a < 0x80397C00u; a++) WU8(a, 0xA5u ^ ((a * 29u) & 0xFFu) ^ 0x01u);
}
/* edit: dirty the whole scorch-ring state 0x80399A70..0x80399AD9 (u8 count,
 * pad, u16, 100-byte ring, u16 handle written by 0x800B24EC) with a nonzero
 * pattern, so the reset's every store and the callee's handle write are
 * observable (the captured dumps already hold the reset values there). */
static void a8cc_dirty(void)
{
    uint32_t a;
    for (a = 0x80399A70u; a < 0x80399ADAu; a++) WU8(a, 0x5Au ^ ((a * 37u) & 0xFFu) ^ 0x01u);
}
static void s_a8cc_dirty(MipsCpu *c) { (void)c; a8cc_dirty(); }
/* + D_80140BDC edits: a3 = (s8)(BDC - 1) for BDC = 0 (-1) and 0x81 (-128 sign) */
static void s_a8cc_bdc0(MipsCpu *c)  { (void)c; a8cc_dirty(); WU8(0x80140BDCu, 0); }
static void s_a8cc_bdc81(MipsCpu *c) { (void)c; a8cc_dirty(); WU8(0x80140BDCu, 0x81); }
/* edit: alias the resource slot that holds "SCORCH_MARK" (index = captured
 * handle >> 10) into slot 0 (name table 0x80151AE8 + 8*i and slot record
 * 0x80156D38 + 20*i), so the lookup result depends on the start index a2 = 0:
 * a2 = 0 -> handle (0 << 10) | entry, a2 >= 1 -> the original slot. */
static void s_a8cc_slot0(MipsCpu *c)
{
    uint32_t i = BU16(0x80399AD8u) >> 10, k;
    (void)c;
    for (k = 0; k < 8; k++)  WU8(0x80151AE8u + k, BU8(0x80151AE8u + 8u * i + k));
    for (k = 0; k < 20; k++) WU8(0x80156D38u + k, BU8(0x80156D38u + 20u * i + k));
    a8cc_dirty();
}
static void s_p0(MipsCpu *c) { cpu_set_args(c, 0, 0, 0, 0); }
static void s_p1(MipsCpu *c) { cpu_set_args(c, 1, 0, 0, 0); }
static void s_d328_xf(MipsCpu *c)   { cpu_set_reg(c, 17, 4); cpu_set_reg(c, 18, 0xFFFFFFFF); cpu_set_reg(c, 19, 0x2000); cpu_set_reg(c, 20, 0); }
static void s_d328_noxf(MipsCpu *c) { cpu_set_reg(c, 17, 4); cpu_set_reg(c, 18, 0xFFFFFFFF); cpu_set_reg(c, 19, 0x2080); cpu_set_reg(c, 20, 1); }
static void s_d3a4_hit(MipsCpu *c)    { cpu_set_args(c, P0, P1, 120, 0); }
/* edit: target armour bit (+0x38C |= 4) to reach the 0.2f scale path */
static void s_d3a4_armour(MipsCpu *c) { wr32(P1 + 0x38C, 4); cpu_set_args(c, P0, P1, 123, 0); }
static void s_d3a4_kill(MipsCpu *c)   { cpu_set_args(c, P0, P1, 900, 0); }
static void s_d3a4_self(MipsCpu *c)   { cpu_set_args(c, P1, P1, 50, 0); }
/* edit: target car marked dead -> early out */
static void s_d3a4_dead(MipsCpu *c)   { WU8(0x8014A250u + 0x808u * BS8(P1 + 0x35B) + 0x640, 1); cpu_set_args(c, P0, P1, 50, 0); }
/* edit: s16 wrap case old=1, amount=32770 -> +32767, no kill (service_pair note) */
static void s_d3a4_wrap(MipsCpu *c)   { WU16(P1 + 0x386, 1); cpu_set_args(c, P0, P1, 32770, 0); }
/* D798 with the 0x8010D2C4 contract: origin = endpoint, radius_sq 400.0, magnitude 1600 */
static void s_d798_p1(MipsCpu *c)
{
    uint32_t o = P1 + 8;
    cpu_set_args(c, o, o, 0, 0x43C80000u); cpu_stack_arg(c, 0, 1600);
}
/* blast 10 units off P1 (scratch vector), large radius: both players in range */
static void s_d798_off(MipsCpu *c)
{
    uint32_t v = 0x80820000u;
    WF32(v, BF32(P1 + 8) + 10.0f); WF32(v + 4, BF32(P1 + 12)); WF32(v + 8, BF32(P1 + 16) - 3.0f);
    WF32(v + 12, BF32(P0 + 8)); WF32(v + 16, BF32(P0 + 12)); WF32(v + 20, BF32(P0 + 16));
    cpu_set_args(c, v, v + 12, 0, f2u(250000.0f)); cpu_stack_arg(c, 0, 1600);
}
/* edit: P1 holds kind 5 (shield) -> transform + angle attenuation path */
static void s_d798_shield(MipsCpu *c) { WU8(P1 + 0x384, 5); s_d798_off(c); }
static void s_d798_shield2(MipsCpu *c)
{
    uint32_t v = 0x80820000u;
    WU8(P1 + 0x384, 5);
    WF32(v, BF32(P1 + 8) - 4.0f); WF32(v + 4, BF32(P1 + 12) + 1.0f); WF32(v + 8, BF32(P1 + 16) + 9.0f);
    WF32(v + 12, BF32(P1 + 8) + 30.0f); WF32(v + 16, BF32(P1 + 12)); WF32(v + 20, BF32(P1 + 16) - 2.0f);
    cpu_set_args(c, v, v + 12, 0, f2u(400.0f)); cpu_stack_arg(c, 0, 1600);
}

static void s_d054_0(MipsCpu *c) { cpu_set_args(c, 0, P0 + 8, 0, 0); }
static void s_d054_1(MipsCpu *c) { cpu_set_args(c, 1, P1 + 8, 0, 0); }
static void s_d054_2(MipsCpu *c) { cpu_set_args(c, 2, P0 + 8, 0, 0); }
static void s_d054_3(MipsCpu *c) { cpu_set_args(c, 3, P1 + 8, 0, 0); }
static void s_d200(MipsCpu *c, int mode, int flags)
{
    uint32_t r = BU32(0x8039A530u);
    if (flags >= 0) WU8(r + 7, (uint32_t)flags);   /* edit: record flag byte */
    cpu_set_reg(c, 17, r); cpu_set_args(c, (uint32_t)mode, 0, 0, 0);
}
static void s_d200_m0(MipsCpu *c) { s_d200(c, 0, -1); }
static void s_d200_m1(MipsCpu *c) { s_d200(c, 1, 0x92); }
static void s_d200_m2(MipsCpu *c) { s_d200(c, 2, 0x22); }
static void s_d200_f80(MipsCpu *c) { s_d200(c, 0, 0x80 | 0x40); }
/* edits: record kind (+6) and flags (+7) to reach each matrix-scale branch */
static void s_d200_k(MipsCpu *c, int kind, int flags, int mode) { WU8(BU32(0x8039A530u) + 6, (uint32_t)kind); s_d200(c, mode, flags); }
static void s_d200_k0_80(MipsCpu *c) { s_d200_k(c, 0, 0xC0, 0); }
static void s_d200_k0_40(MipsCpu *c) { s_d200_k(c, 0, 0x40, 0); }
static void s_d200_k1_90(MipsCpu *c) { s_d200_k(c, 1, 0x90, 2); }
static void s_d200_k8_92(MipsCpu *c) { s_d200_k(c, 8, 0x92, 1); }
static void s_d200_k0_90(MipsCpu *c) { s_d200_k(c, 0, 0x90, 0); }
/* edit: move P1 onto the kind-7 ring centre so it is inside 4r */
static void s_d498_hit(MipsCpu *c)
{
    uint32_t r = BU32(0x8039A530u), o = BU32(r + 0x60);
    WF32(P1 + 8, BF32(o + 0x2C) + 3.0f); WF32(P1 + 12, BF32(o + 0x30) + 1.0f); WF32(P1 + 16, BF32(o + 0x34) - 2.0f);
    cpu_set_reg(c, 18, r);
}
static void s_d498_miss(MipsCpu *c) { cpu_set_reg(c, 18, BU32(0x8039A530u)); }
/* DA78: segment prev -> rec.pos; edit: P1 placed beside the segment midpoint */
static void s_da78(MipsCpu *c, float px, float py, float pz, int shield)
{
    uint32_t r = BU32(0x8039A530u), prev = 0x80820100u;
    float x = BF32(r + 0x20), y = BF32(r + 0x24), z = BF32(r + 0x28);
    WF32(prev, x - 40.0f); WF32(prev + 4, y - 2.0f); WF32(prev + 8, z - 30.0f);
    WF32(P1 + 8, x - 20.0f + px); WF32(P1 + 12, y - 1.0f + py); WF32(P1 + 16, z - 15.0f + pz);
    if (shield) WU8(P1 + 0x384, 5);
    cpu_set_reg(c, 17, r); cpu_set_reg(c, 18, prev);
}
static void s_da78_hit(MipsCpu *c)    { s_da78(c, 1.0f, -0.5f, -1.0f, 0); }
static void s_da78_shield(MipsCpu *c) { s_da78(c, -1.0f, 0.5f, 1.0f, 1); }
static void s_da78_miss(MipsCpu *c)   { s_da78(c, 30.0f, 0.0f, -30.0f, 0); }
static void s_da78_high(MipsCpu *c)   { s_da78(c, 0.0f, -9.0f, 0.0f, 0); }
/* DDDC: edit: P1 placed ahead of the projectile along each matrix row */
static void s_dddc(MipsCpu *c, int row, float side)
{
    uint32_t r = BU32(0x8039A530u), m = r + 0x38 + 12u * (uint32_t)row;
    WF32(P1 + 8, BF32(r + 0x20) + 100.0f * BF32(m) + side);
    WF32(P1 + 12, BF32(r + 0x24) + 100.0f * BF32(m + 4) + side * 0.5f);
    WF32(P1 + 16, BF32(r + 0x28) + 100.0f * BF32(m + 8));
    cpu_set_args(c, r, 0, 0, 0);
}
static void s_dddc_r2a(MipsCpu *c) { s_dddc(c, 2, 20.0f); }
static void s_dddc_r2b(MipsCpu *c) { s_dddc(c, 2, -20.0f); }
static void s_dddc_r0(MipsCpu *c)  { s_dddc(c, 0, 5.0f); }
static void s_dddc_nat(MipsCpu *c) { cpu_set_args(c, BU32(0x8039A530u), 0, 0, 0); }
static void s_f568(MipsCpu *c, int row, int weapon)
{
    uint32_t m = P0 + 0x2C + 12u * (uint32_t)row;
    if (weapon >= 0) WU8(P0 + 0x384, (uint32_t)weapon);
    if (row >= 0) {
        WF32(P1 + 8, BF32(P0 + 8) + 150.0f * BF32(m) + 10.0f);
        WF32(P1 + 12, BF32(P0 + 12) + 150.0f * BF32(m + 4) + 3.0f);
        WF32(P1 + 16, BF32(P0 + 16) + 150.0f * BF32(m + 8));
    }
    cpu_set_args(c, P0, 0, 0, 0);
}
static void s_f568_nat(MipsCpu *c) { s_f568(c, -1, -1); }
static void s_f568_r2(MipsCpu *c)  { s_f568(c, 2, 4); }
static void s_f568_r2n(MipsCpu *c) { s_f568(c, 2, 8); }
static void s_f938(MipsCpu *c, uint32_t st, float t4, float t8, float sc)
{
    WU32(P0 + 0x38C, st); WF32(P0 + 0x390, t4); WF32(P0 + 0x394, t8); WF32(P0 + 0x398, sc);
    cpu_set_reg(c, 18, P0); cpu_set_reg(c, 19, 0x8014A250u + 0x808u * BS8(P0 + 0x35B));
    cpu_set_reg(c, 16, P0 + 0x38C); cpu_set_reg(c, 21, (uint32_t)BS8(P0 + 0x35B));
}
/* edits: status word/timers set to reach each phase of the state machine */
static void s_f938_armour(MipsCpu *c)  { s_f938(c, 1, 0.01f, 0.0f, 0.0f); }
static void s_f938_arm_run(MipsCpu *c) { s_f938(c, 1, 5.0f, 0.0f, 0.0f); }
static void s_f938_grow(MipsCpu *c)    { s_f938(c, 2 | 8, 0.0f, 0.0f, 0.1f); }
static void s_f938_grow_cap(MipsCpu *c){ s_f938(c, 2 | 8, 0.0f, 0.0f, 9.0f); }
static void s_f938_hold(MipsCpu *c)    { s_f938(c, 2 | 4 | 1, 3.0f, 0.0f, 0.5f); }
static void s_f938_shrink(MipsCpu *c)  { s_f938(c, 2 | 0x10, 0.0f, 0.0f, 0.5f); }
static void s_f938_end(MipsCpu *c)     { s_f938(c, 2 | 0x10 | 1, 0.0f, 0.0f, 0.01f); }
static void s_f938_wait(MipsCpu *c)    { s_f938(c, 2 | 4, 0.0f, 5.0f, 0.7f); }


/* ---- E114 edits (documented; applied identically to REF and CAND) ---- */
static uint32_t first_rec(void) { return BU32(0x8039A530u); }
/* car hit: P1 placed on the projectile's next segment (x/z), 1 unit low */
static void s_e114_carhit(MipsCpu *c)
{
    uint32_t r = first_rec();
    float dtv = BF32(0x8002EB94u);
    if (BU8(r + 6) == 2) {   /* lob: along velocity */
        WF32(P1 + 8, BF32(r + 0x20) + BF32(r + 0x14) * 0.5f * dtv);
        WF32(P1 + 12, BF32(r + 0x24) + BF32(r + 0x18) * 0.5f * dtv - 1.0f);
        WF32(P1 + 16, BF32(r + 0x28) + BF32(r + 0x1C) * 0.5f * dtv);
    } else {
        float k = BU8(r + 6) == 0 ? 500.0f : 1000.0f;
        WF32(P1 + 8, BF32(r + 0x20) + BF32(r + 0x50) * k * dtv);
        WF32(P1 + 12, BF32(r + 0x24) - 1.0f);
        WF32(P1 + 16, BF32(r + 0x28) + BF32(r + 0x58) * k * dtv);
    }
    (void)c;
}
static void s_e114_carhit_defl(MipsCpu *c) { s_e114_carhit(c); WU8(first_rec() + 7, BU8(first_rec() + 7) | 1); }
/* fuse: lifetime just above one frame -> timed explosion branch */
static void s_e114_fuse(MipsCpu *c) { WF32(first_rec() + 8, BF32(0x8002EB94u) * 1.5f); (void)c; }
/* expiry: lifetime below one frame -> release + free */
static void s_e114_expire(MipsCpu *c) { WF32(first_rec() + 8, BF32(0x8002EB94u) * 0.5f); (void)c; }
/* held mine: owner arming state 1 with no objects yet (creation path) */
static void s_e114_arm(MipsCpu *c)
{
    uint32_t r = first_rec(), pl = 0x80152818u + 0x3B8u * (uint32_t)BS8(r + 4);
    WU32(pl + 0x3A4, 1); WU32(r + 0x60, 0); WU32(r + 0x64, 0); WU8(pl + 0x384, 3);
    (void)c;
}
/* held mine: fire pressed (input +4 & +0x3C) -> drop */
static void s_e114_drop(MipsCpu *c)
{
    uint32_t r = first_rec(), pl = 0x80152818u + 0x3B8u * (uint32_t)BS8(r + 4), in = BU32(pl + 0x380);
    WU32(pl + 0x3A4, 2); WU8(pl + 0x384, 3);
    WU32(in + 4, BU32(in + 0x3C));
    (void)c;
}
/* held mine whose owner lost the weapon -> release */
static void s_e114_unheld(MipsCpu *c)
{
    uint32_t r = first_rec(), pl = 0x80152818u + 0x3B8u * (uint32_t)BS8(r + 4);
    WU32(pl + 0x3A4, 2); WU8(pl + 0x384, 8);
    (void)c;
}


/* ---- FCE0 edits: P0 holds weapon k with ammo, refire timer 0, fire pressed */
static void s_fce0_fire(int k)
{
    uint32_t in = BU32(P0 + 0x380);
    WU8(P0 + 0x384, (uint32_t)k); WU8(P0 + 0x385, 5); WF32(P0 + 0x3AC, 0.0f);
    WU32(in + 4, BU32(in + 0x3C));
}
static void s_fce0_f0(MipsCpu *c) { s_fce0_fire(0); (void)c; }
static void s_fce0_f1(MipsCpu *c) { s_fce0_fire(1); (void)c; }
static void s_fce0_f2(MipsCpu *c) { s_fce0_fire(2); (void)c; }
static void s_fce0_f3(MipsCpu *c) { s_fce0_fire(3); WU32(P0 + 0x3A4, 0); (void)c; }
static void s_fce0_f4(MipsCpu *c) { s_fce0_fire(4); (void)c; }
static void s_fce0_f6(MipsCpu *c) { s_fce0_fire(6); (void)c; }
static void s_fce0_f7(MipsCpu *c) { s_fce0_fire(7); (void)c; }
static void s_fce0_f8(MipsCpu *c) { s_fce0_fire(8); (void)c; }
/* kind 1 held fire (+8 held mask) */
static void s_fce0_f1held(MipsCpu *c)
{
    uint32_t in = BU32(P0 + 0x380);
    WU8(P0 + 0x384, 1); WU8(P0 + 0x385, 50); WF32(P0 + 0x3AC, 0.0f);
    WU32(in + 4, 0); WU32(in + 8, BU32(in + 0x3C)); (void)c;
}
/* drop button (+0x30 & +4) */
static void s_fce0_drop(MipsCpu *c)
{
    uint32_t in = BU32(P0 + 0x380);
    WU8(P0 + 0x384, 4); WU8(P0 + 0x385, 3); WU32(in + 4, BU32(in + 0x30)); (void)c;
}
/* kind 5 out of ammo: car stats restored, weapon cleared */
static void s_fce0_k5empty(MipsCpu *c) { WU8(P0 + 0x384, 5); WU8(P0 + 0x385, 0); (void)c; }
/* refire timer running */
static void s_fce0_timer(MipsCpu *c) { s_fce0_fire(0); WF32(P0 + 0x3AC, 0.5f); (void)c; }
/* both players fire (P1 too) */
static void s_fce0_both(MipsCpu *c)
{
    uint32_t in1 = BU32(P1 + 0x380);
    s_fce0_fire(2);
    WU8(P1 + 0x384, 6); WU8(P1 + 0x385, 2); WF32(P1 + 0x3AC, 0.0f); WU32(in1 + 4, BU32(in1 + 0x3C));
    (void)c;
}


static void s_a95c_p0(MipsCpu *c) { cpu_set_reg(c, 20, 0); }
/* edit: copy a live HUD handle (P1 slot) into P0's lock-on slot 2 */
static void s_aa14_live(MipsCpu *c)
{
    uint32_t h = 0xFFFFFFFFu; int k;
    for (k = 0; k < 5 && h == 0xFFFFFFFFu; k++) h = BU32(0x80399550u + 328u + 4u * (uint32_t)k);
    WU32(0x80399120u + 8u, h); cpu_set_args(c, 0, 0, 0, 0);
}
static void s_a95c_p1(MipsCpu *c) { cpu_set_reg(c, 20, 1); }
/* edit: HUD slot free (+0x2F6 = -1) so the attach path runs */
static void s_c910_free0(MipsCpu *c) { WU16(P0 + 0x2F6, 0xFFFF); cpu_set_args(c, 0, 0, 0, 0); }
static void s_c910_free1(MipsCpu *c) { WU16(P1 + 0x2F6, 0xFFFF); cpu_set_args(c, 1, 0, 0, 0); }


/* pickups: the 16 real Battle-1 pickup objects at 0x8014D280 (stride 0x70).
 * edit: mark one touched (+4 |= 4) by P0 (+0x5C = 0); optional type edit. */
static uint32_t pickup_with_type(int type)
{
    uint32_t a;
    for (a = 0x8014D280u; a < 0x8014D280u + 16u * 0x70u; a += 0x70)
        if (BS16(a + 0x50) == type) return a;
    return 0x8014D280u;
}
static void s_pick(MipsCpu *c, int type, int force_type, int same)
{
    uint32_t o = pickup_with_type(type);
    if (force_type) WU16(o + 0x50, (uint32_t)force_type);
    WU8(o + 4, BU8(o + 4) | 4); WU8(o + 0x5C, 0);
    if (same >= 0) { WU8(P0 + 0x384, (uint32_t)same); WU8(P0 + 0x385, 2); }
    cpu_set_args(c, o, 0, 0, 0);
}
static void s_pick350(MipsCpu *c) { s_pick(c, 350, 0, -1); }
static void s_pick351(MipsCpu *c) { s_pick(c, 351, 0, -1); }
static void s_pick352(MipsCpu *c) { s_pick(c, 352, 0, -1); }
static void s_pick353(MipsCpu *c) { s_pick(c, 354, 353, -1); }
static void s_pick354(MipsCpu *c) { s_pick(c, 354, 0, -1); }
static void s_pick355(MipsCpu *c) { s_pick(c, 355, 0, -1); }
static void s_pick356(MipsCpu *c) { s_pick(c, 356, 0, -1); }
static void s_pick357(MipsCpu *c) { s_pick(c, 357, 0, -1); }
static void s_pick358(MipsCpu *c) { s_pick(c, 358, 0, -1); }
static void s_pick359(MipsCpu *c) { s_pick(c, 354, 359, -1); }
static void s_pick360(MipsCpu *c) { s_pick(c, 360, 0, -1); }
static void s_pick_bad(MipsCpu *c) { s_pick(c, 354, 400, -1); }
static void s_pick_same(MipsCpu *c) { s_pick(c, 356, 0, 4); }
static void s_pick_idle(MipsCpu *c) { cpu_set_args(c, pickup_with_type(352), 0, 0, 0); }
static void s_pick_e8(MipsCpu *c) { s_pick(c, 350, 0, -1); WU32(P0 + 0xE8, BU32(P0 + 0xE8) | 0x10); }


/* contact mine: a Battle-1 object record reused as the mine (edit: victim
 * P1 @+0x5C, owner P0 @+0x65, blast point +0x44 offset from P1 along row k) */
static void s_mine(MipsCpu *c, int shield, float k)
{
    uint32_t o = 0x8014D280u;
    WU8(o + 0x5C, 1); WU8(o + 0x65, 0);
    WF32(o + 0x44, BF32(P1 + 8) + k * BF32(P1 + 0x2C + 24));
    WF32(o + 0x48, BF32(P1 + 12) + k * BF32(P1 + 0x2C + 28));
    WF32(o + 0x4C, BF32(P1 + 16) + k * BF32(P1 + 0x2C + 32));
    if (shield) WU8(P1 + 0x384, 5);
    cpu_set_args(c, o, 0, 0, 0);
}
static void s_mine_plain(MipsCpu *c)  { s_mine(c, 0, 3.0f); }
static void s_mine_front(MipsCpu *c)  { s_mine(c, 1, 3.0f); }
static void s_mine_back(MipsCpu *c)   { s_mine(c, 1, -3.0f); }
static void s_mine_dead(MipsCpu *c)   { s_mine(c, 0, 3.0f); WU8(0x8014A250u + 0x808u * 1u + 0x640, 1); }


/* pickup respawn edits: timer about to expire / current pickup taken */
static void s_resp_expire(uint32_t off) { WF32(0x80399AE0u + off, 0.001f); }
static void s_resp_taken(uint32_t off, uint32_t slot_off)
{
    uint32_t o = BU32(BU32(0x80399AF0u) + 8u * (uint32_t)BS8(0x80399AE0u + slot_off));
    WF32(0x80399AE0u + off, -2.0f); WU8(o + 4, BU8(o + 4) & ~2u);
}
static void s_d38_exp(MipsCpu *c) { s_resp_expire(4); (void)c; }
static void s_d38_taken(MipsCpu *c) { s_resp_taken(4, 1); (void)c; }
static void s_b10_exp(MipsCpu *c) { s_resp_expire(0xC); (void)c; }
static void s_b10_taken(MipsCpu *c) { s_resp_taken(0xC, 2); (void)c; }
static void s_f60_armour(MipsCpu *c, int st, float t, int alpha)
{
    WU32(P0 + 0x38C, 1); WU8(P0 + 0x3A2, (uint32_t)st); WF32(P0 + 0x3A8, t); WU8(P0 + 0x3A1, (uint32_t)alpha);
    WU8(P0 + 0x3A0, 3); WU32(P1 + 0x38C, 1); WU8(P1 + 0x3A2, 2); WF32(P1 + 0x3A8, 0.0f);
    s_resp_expire(8); (void)c;
}
static void s_f60_a1(MipsCpu *c) { s_f60_armour(c, 1, 0.5f, 0x14); }
static void s_f60_a1low(MipsCpu *c) { s_f60_armour(c, 1, 0.5f, 0x04); }
static void s_f60_a1done(MipsCpu *c) { s_f60_armour(c, 1, 0.0f, 0x80); }
static void s_f60_a2(MipsCpu *c) { s_f60_armour(c, 2, 0.5f, 0xFA); }
static void s_f60_a3(MipsCpu *c) { s_f60_armour(c, 3, 0.5f, 0x80); }


/* edit: both players hold weapons with ammo (P1 ammo -1 for the skip path) */
/* edit: the display-list cursor D_80149438 is null between frames in a dump;
 * point it at 0x807C0000 so the HUD's emitted Gfx commands land in compared
 * RDRAM (REF and CAND must emit identical DL bytes). */
static void dl_on(void) { WU32(0x80149438u, 0x807C0000u); }
static void s_dl(MipsCpu *c) { dl_on(); (void)c; }
static void s_ammo_hud(MipsCpu *c) { dl_on(); WU8(P0 + 0x384, 4); WU8(P0 + 0x385, 3); WU8(P1 + 0x384, 2); WU8(P1 + 0x385, 0xFF); (void)c; }
static void s_ammo_hud2(MipsCpu *c) { dl_on(); WU8(P0 + 0x384, 1); WU8(P0 + 0x385, 87); WU8(P1 + 0x384, 6); WU8(P1 + 0x385, 12); (void)c; }


/* edits: HUD-setup guard cleared; gameplay mode forced to reach each branch */
static void s_925d0(int gm) { WU32(0x80395ED4u, 0); if (gm >= 0) WU32(0x8014A110u, (uint32_t)gm); dl_on(); }
static void s_925d0_6(MipsCpu *c) { s_925d0(6); (void)c; }
static void s_925d0_4(MipsCpu *c) { s_925d0(4); (void)c; }
static void s_925d0_0(MipsCpu *c) { s_925d0(0); (void)c; }


/* scoreboard edits: scores, and hit-event ring entries mid-flight / retiring */
static void s_score(MipsCpu *c, int t0, int t1)
{
    uint32_t e = 0x80395E70u;
    dl_on();
    WU8(P0 + 0x3A3, 3); WU8(P1 + 0x3A3, 0xFE);
    WU8(e, 1); WU8(e + 1, (uint32_t)t0); WU8(e + 2, 1); WU8(e + 3, 0); WU8(e + 0x14, 2);
    WF32(e + 4, 40.0f); WF32(e + 8, 30.0f); WF32(e + 0xC, 200.0f); WF32(e + 0x10, 150.0f);
    e += 0x18;
    WU8(e, 1); WU8(e + 1, (uint32_t)t1); WU8(e + 2, 0); WU8(e + 3, 0); WU8(e + 0x14, 0xFF);
    WF32(e + 4, 10.0f); WF32(e + 8, 20.0f); WF32(e + 0xC, 100.0f); WF32(e + 0x10, 50.0f);
    (void)c;
}
static void s_score_fly(MipsCpu *c) { s_score(c, 7, 20); }
static void s_score_retire(MipsCpu *c) { s_score(c, 41, 45); }
/* edit: 3-player count (0x8014A108) to reach the name/box drawing branches */
static void s_score_3p(MipsCpu *c) { s_score(c, 12, 30); WU16(0x8014A108u, 3); }

static void s_e088_head(MipsCpu *c) { cpu_set_reg(c, 17, BU32(0x8039A530u)); }
static void s_914b4_pos(MipsCpu *c) { cpu_set_args(c, 0, 1, 5, 0); }
static void s_914b4_neg(MipsCpu *c) { cpu_set_args(c, 1, 0, 0xFFFFFFFF, 0); }

const Case g_cases[] = {
    { "CA24_p0_battle",      "battle_k2.bin.gz",    0x8038CA24, 0, 0, s_p0,   ad_CA24, RET_NONE },
    { "CA24_p1_race",        "race_t1.bin.gz",      0x8038CA24, 0, 0, s_p1,   ad_CA24, RET_NONE },
    { "D1A8_direct",         "battle_start.bin.gz", 0x8038D1A8, 0, 0, s_none, ad_D1A8, RET_NONE },
    { "D1A8_dirty",          "battle_start.bin.gz", 0x8038D1A8, 0, 0, s_d1a8_dirty, ad_D1A8, RET_NONE, 64 },
    { "D1A8_dirty_k2",       "battle_k2.bin.gz",    0x8038D1A8, 0, 0, s_d1a8_dirty, ad_D1A8, RET_NONE, 64 },
    { "D328_transform",      "battle_k2.bin.gz",    0x8038D328, 0, 0, s_d328_xf,   ad_D328, RET_V0 },
    { "D328_no_transform",   "battle_k3.bin.gz",    0x8038D328, 0, 0, s_d328_noxf, ad_D328, RET_V0 },
    { "D3A4_hit",            "battle_start.bin.gz", 0x8038D3A4, 0, 0, s_d3a4_hit,    ad_D3A4, RET_NONE },
    { "D3A4_armour",         "battle_start.bin.gz", 0x8038D3A4, 0, 0, s_d3a4_armour, ad_D3A4, RET_NONE },
    { "D3A4_kill",           "battle_k7.bin.gz",    0x8038D3A4, 0, 0, s_d3a4_kill,   ad_D3A4, RET_NONE },
    { "D3A4_self",           "battle_start.bin.gz", 0x8038D3A4, 0, 0, s_d3a4_self,   ad_D3A4, RET_NONE },
    { "D3A4_dead",           "battle_start.bin.gz", 0x8038D3A4, 0, 0, s_d3a4_dead,   ad_D3A4, RET_NONE },
    { "D3A4_wrap",           "battle_start.bin.gz", 0x8038D3A4, 0, 0, s_d3a4_wrap,   ad_D3A4, RET_NONE },
    { "D798_c974_contract",  "battle_k2.bin.gz",    0x8038D798, 0, 0, s_d798_p1,     ad_D798, RET_NONE },
    { "D798_offset_blast",   "battle_k3.bin.gz",    0x8038D798, 0, 0, s_d798_off,    ad_D798, RET_NONE },
    { "D798_shield_front",   "battle_k3.bin.gz",    0x8038D798, 0, 0, s_d798_shield, ad_D798, RET_NONE },
    { "D798_shield_side",    "battle_start.bin.gz", 0x8038D798, 0, 0, s_d798_shield2, ad_D798, RET_NONE },
    { "E088_kind2",          "battle_k2.bin.gz",    0x8038E088, 0, 0, s_e088_head,   ad_E088, RET_NONE },
    { "E088_kind3",          "battle_k3.bin.gz",    0x8038E088, 0, 0, s_e088_head,   ad_E088, RET_NONE },
    { "E088_kind7",          "battle_k7.bin.gz",    0x8038E088, 0, 0, s_e088_head,   ad_E088, RET_NONE },
    { "91490_direct",        "battle_start.bin.gz", 0x80391490, 0, 0, s_none, ad_91490, RET_NONE },
    { "914A8_direct",        "battle_k1.bin.gz",    0x803914A8, 0, 0, s_none, ad_914A8, RET_NONE },
    { "914B4_pos",           "battle_k2.bin.gz",    0x803914B4, 0, 0, s_914b4_pos, ad_914B4, RET_NONE },
    { "914B4_neg",           "battle_k2.bin.gz",    0x803914B4, 0, 0, s_914b4_neg, ad_914B4, RET_NONE },
    { "914B4_race",          "race_t1.bin.gz",      0x803914B4, 0, 0, s_914b4_pos, ad_914B4, RET_NONE },
    { "D054_type0",          "battle_k2.bin.gz",    0x8038D054, 0, 0, s_d054_0, ad_D054, RET_V0 },
    { "D054_type1",          "battle_k3.bin.gz",    0x8038D054, 0, 0, s_d054_1, ad_D054, RET_V0 },
    { "D054_type2",          "battle_start.bin.gz", 0x8038D054, 0, 0, s_d054_2, ad_D054, RET_V0 },
    { "D054_type3",          "race_t1.bin.gz",      0x8038D054, 0, 0, s_d054_3, ad_D054, RET_V0 },
    { "D200_mode0_k2",       "battle_k2.bin.gz",    0x8038D200, 0, 0, s_d200_m0, ad_D200, RET_NONE },
    { "D200_mode1_k3",       "battle_k3.bin.gz",    0x8038D200, 0, 0, s_d200_m1, ad_D200, RET_NONE },
    { "D200_mode2_k7",       "battle_k7.bin.gz",    0x8038D200, 0, 0, s_d200_m2, ad_D200, RET_NONE },
    { "D200_flag80_k2",      "battle_k2.bin.gz",    0x8038D200, 0, 0, s_d200_f80, ad_D200, RET_NONE },
    { "D200_k0_flag80",      "battle_k2.bin.gz",    0x8038D200, 0, 0, s_d200_k0_80, ad_D200, RET_NONE },
    { "D200_k0_flag40",      "battle_k2.bin.gz",    0x8038D200, 0, 0, s_d200_k0_40, ad_D200, RET_NONE },
    { "D200_k1_flag90",      "battle_k2.bin.gz",    0x8038D200, 0, 0, s_d200_k1_90, ad_D200, RET_NONE },
    { "D200_k8_flag92",      "battle_k2.bin.gz",    0x8038D200, 0, 0, s_d200_k8_92, ad_D200, RET_NONE },
    { "D200_k0_flag90",      "battle_k2.bin.gz",    0x8038D200, 0, 0, s_d200_k0_90, ad_D200, RET_NONE },
    { "D054_type3_battle",   "battle_k2.bin.gz",    0x8038D054, 0, 0, s_d054_3, ad_D054, RET_V0 },
    { "D498_ring_hit",       "battle_k7.bin.gz",    0x8038D498, 0, 0, s_d498_hit, ad_D498, RET_NONE },
    { "D498_ring_miss",      "battle_k7.bin.gz",    0x8038D498, 0, 0, s_d498_miss, ad_D498, RET_NONE },
    { "DA78_hit",            "battle_k2.bin.gz",    0x8038DA78, 0, 0, s_da78_hit, ad_DA78, RET_V0 },
    { "DA78_shield",         "battle_k2.bin.gz",    0x8038DA78, 0, 0, s_da78_shield, ad_DA78, RET_V0 },
    { "DA78_miss",           "battle_k2.bin.gz",    0x8038DA78, 0, 0, s_da78_miss, ad_DA78, RET_V0 },
    { "DA78_high",           "battle_k7.bin.gz",    0x8038DA78, 0, 0, s_da78_high, ad_DA78, RET_V0 },
    { "DA78_kind3",          "battle_k3.bin.gz",    0x8038DA78, 0, 0, s_da78_hit, ad_DA78, RET_V0 },
    { "DDDC_row2_left",      "battle_k2.bin.gz",    0x8038DDDC, 0, 0, s_dddc_r2a, ad_DDDC, RET_NONE },
    { "DDDC_row2_right",     "battle_k2.bin.gz",    0x8038DDDC, 0, 0, s_dddc_r2b, ad_DDDC, RET_NONE },
    { "DDDC_row0",           "battle_k3.bin.gz",    0x8038DDDC, 0, 0, s_dddc_r0, ad_DDDC, RET_NONE },
    { "DDDC_natural",        "battle_k7.bin.gz",    0x8038DDDC, 0, 0, s_dddc_nat, ad_DDDC, RET_NONE },
    { "F568_natural",        "battle_k2.bin.gz",    0x8038F568, 0, 0, s_f568_nat, ad_F568, RET_NONE },
    { "F568_target_w4",      "battle_start.bin.gz", 0x8038F568, 0, 0, s_f568_r2, ad_F568, RET_NONE },
    { "F568_target_w8",      "battle_k3.bin.gz",    0x8038F568, 0, 0, s_f568_r2n, ad_F568, RET_NONE },
    { "F938_armour_expire",  "battle_k2.bin.gz",    0x8038F938, 0, 0, s_f938_armour, ad_F938, RET_NONE },
    { "F938_armour_run",     "battle_k2.bin.gz",    0x8038F938, 0, 0, s_f938_arm_run, ad_F938, RET_NONE },
    { "F938_grow",           "battle_k2.bin.gz",    0x8038F938, 0, 0, s_f938_grow, ad_F938, RET_NONE },
    { "F938_grow_cap",       "battle_k3.bin.gz",    0x8038F938, 0, 0, s_f938_grow_cap, ad_F938, RET_NONE },
    { "F938_hold",           "battle_k7.bin.gz",    0x8038F938, 0, 0, s_f938_hold, ad_F938, RET_NONE },
    { "F938_shrink",         "battle_start.bin.gz", 0x8038F938, 0, 0, s_f938_shrink, ad_F938, RET_NONE },
    { "F938_end",            "battle_k2.bin.gz",    0x8038F938, 0, 0, s_f938_end, ad_F938, RET_NONE },
    { "F938_wait",           "battle_k1.bin.gz",    0x8038F938, 0, 0, s_f938_wait, ad_F938, RET_NONE },
    { "F568_from_FCE0",      "battle_k2.bin.gz",    0x8038F568, 0x8038FCE0, 1, s_none, ad_F568, RET_NONE },
    { "E114_k2_direct",      "battle_k2.bin.gz",    0x8038E114, 0, 0, s_none, ad_E114, RET_NONE },
    { "E114_k3_direct",      "battle_k3.bin.gz",    0x8038E114, 0, 0, s_none, ad_E114, RET_NONE },
    { "E114_k7_direct",      "battle_k7.bin.gz",    0x8038E114, 0, 0, s_none, ad_E114, RET_NONE },
    { "E114_k2_from_FCE0",   "battle_k2.bin.gz",    0x8038E114, 0x8038FCE0, 1, s_none, ad_E114, RET_NONE },
    { "E114_empty_list",     "battle_start.bin.gz", 0x8038E114, 0, 0, s_none, ad_E114, RET_NONE },
    { "E114_fl_k2_bounce",   "fl_k2_005.bin.gz",    0x8038E114, 0, 0, s_none, ad_E114, RET_NONE },
    { "E114_fl_k3_land",     "fl_k3_006.bin.gz",    0x8038E114, 0, 0, s_none, ad_E114, RET_NONE },
    { "E114_fl_k3_held",     "fl_k3_017.bin.gz",    0x8038E114, 0, 0, s_none, ad_E114, RET_NONE },
    { "E114_fl_k0_wall",     "fl_k0_007.bin.gz",    0x8038E114, 0, 0, s_none, ad_E114, RET_NONE },
    { "E114_fl_k4_expire",   "fl_k4_007.bin.gz",    0x8038E114, 0, 0, s_none, ad_E114, RET_NONE },
    { "E114_k2_carhit",      "battle_k2.bin.gz",    0x8038E114, 0, 0, s_e114_carhit, ad_E114, RET_NONE },
    { "E114_k0_carhit",      "fl_k0_007.bin.gz",    0x8038E114, 0, 0, s_e114_carhit, ad_E114, RET_NONE },
    { "E114_k0_carhit_defl", "fl_k0_007.bin.gz",    0x8038E114, 0, 0, s_e114_carhit_defl, ad_E114, RET_NONE },
    { "E114_k2_fuse",        "battle_k2.bin.gz",    0x8038E114, 0, 0, s_e114_fuse, ad_E114, RET_NONE },
    { "E114_k2_expire",      "battle_k2.bin.gz",    0x8038E114, 0, 0, s_e114_expire, ad_E114, RET_NONE },
    { "E114_k3_arm",         "fl_k3_017.bin.gz",    0x8038E114, 0, 0, s_e114_arm, ad_E114, RET_NONE },
    { "E114_k3_drop",        "fl_k3_017.bin.gz",    0x8038E114, 0, 0, s_e114_drop, ad_E114, RET_NONE },
    { "E114_k3_unheld",      "fl_k3_017.bin.gz",    0x8038E114, 0, 0, s_e114_unheld, ad_E114, RET_NONE },
    { "FCE0_start",          "battle_start.bin.gz", 0x8038FCE0, 0, 0, s_none, ad_FCE0, RET_NONE },
    { "FCE0_k1",             "battle_k1.bin.gz",    0x8038FCE0, 0, 0, s_none, ad_FCE0, RET_NONE },
    { "FCE0_k2",             "battle_k2.bin.gz",    0x8038FCE0, 0, 0, s_none, ad_FCE0, RET_NONE },
    { "FCE0_k3",             "battle_k3.bin.gz",    0x8038FCE0, 0, 0, s_none, ad_FCE0, RET_NONE },
    { "FCE0_k7",             "battle_k7.bin.gz",    0x8038FCE0, 0, 0, s_none, ad_FCE0, RET_NONE },
    { "FCE0_fl_k2",          "fl_k2_005.bin.gz",    0x8038FCE0, 0, 0, s_none, ad_FCE0, RET_NONE },
    { "FCE0_fl_k3_held",     "fl_k3_017.bin.gz",    0x8038FCE0, 0, 0, s_none, ad_FCE0, RET_NONE },
    { "FCE0_fl_k0",          "fl_k0_007.bin.gz",    0x8038FCE0, 0, 0, s_none, ad_FCE0, RET_NONE },
    { "FCE0_fire_k0",        "battle_start.bin.gz", 0x8038FCE0, 0, 0, s_fce0_f0, ad_FCE0, RET_NONE },
    { "FCE0_fire_k1",        "battle_start.bin.gz", 0x8038FCE0, 0, 0, s_fce0_f1, ad_FCE0, RET_NONE },
    { "FCE0_fire_k1_held",   "battle_k1.bin.gz",    0x8038FCE0, 0, 0, s_fce0_f1held, ad_FCE0, RET_NONE },
    { "FCE0_fire_k2",        "battle_start.bin.gz", 0x8038FCE0, 0, 0, s_fce0_f2, ad_FCE0, RET_NONE },
    { "FCE0_fire_k3_arm",    "battle_start.bin.gz", 0x8038FCE0, 0, 0, s_fce0_f3, ad_FCE0, RET_NONE },
    { "FCE0_fire_k4",        "battle_k2.bin.gz",    0x8038FCE0, 0, 0, s_fce0_f4, ad_FCE0, RET_NONE },
    { "FCE0_fire_k6",        "battle_start.bin.gz", 0x8038FCE0, 0, 0, s_fce0_f6, ad_FCE0, RET_NONE },
    { "FCE0_fire_k7",        "battle_k3.bin.gz",    0x8038FCE0, 0, 0, s_fce0_f7, ad_FCE0, RET_NONE },
    { "FCE0_fire_k8",        "battle_start.bin.gz", 0x8038FCE0, 0, 0, s_fce0_f8, ad_FCE0, RET_NONE },
    { "FCE0_drop",           "battle_start.bin.gz", 0x8038FCE0, 0, 0, s_fce0_drop, ad_FCE0, RET_NONE },
    { "FCE0_k5_empty",       "battle_start.bin.gz", 0x8038FCE0, 0, 0, s_fce0_k5empty, ad_FCE0, RET_NONE },
    { "FCE0_refire_timer",   "battle_start.bin.gz", 0x8038FCE0, 0, 0, s_fce0_timer, ad_FCE0, RET_NONE },
    { "FCE0_both_fire",      "fl_k2_005.bin.gz",    0x8038FCE0, 0, 0, s_fce0_both, ad_FCE0, RET_NONE },
    { "CB20_k2",             "battle_k2.bin.gz",    0x8038CB20, 0, 0, s_none, ad_CB20, RET_NONE },
    { "CB20_k3",             "battle_k3.bin.gz",    0x8038CB20, 0, 0, s_none, ad_CB20, RET_NONE },
    { "CB20_fl_k2",          "fl_k2_005.bin.gz",    0x8038CB20, 0, 0, s_none, ad_CB20, RET_NONE },
    { "CB20_fl_k0",          "fl_k0_007.bin.gz",    0x8038CB20, 0, 0, s_none, ad_CB20, RET_NONE },
    { "CB20_fl_k3",          "fl_k3_006.bin.gz",    0x8038CB20, 0, 0, s_none, ad_CB20, RET_NONE },
    { "CB20_fl_k4",          "fl_k4_007.bin.gz",    0x8038CB20, 0, 0, s_none, ad_CB20, RET_NONE },
    { "CB20_race",           "race_t1.bin.gz",      0x8038CB20, 0, 0, s_none, ad_CB20, RET_NONE },
    { "A8CC_battle",         "battle_k2.bin.gz",    0x8038A8CC, 0, 0, s_none, ad_A8CC, RET_NONE },
    { "A8CC_race",           "race_t1.bin.gz",      0x8038A8CC, 0, 0, s_none, ad_A8CC, RET_NONE },
    { "A8CC_battle_dirty",   "battle_k2.bin.gz",    0x8038A8CC, 0, 0, s_a8cc_dirty, ad_A8CC, RET_NONE, 100 },
    { "A8CC_race_dirty",     "race_t1.bin.gz",      0x8038A8CC, 0, 0, s_a8cc_dirty, ad_A8CC, RET_NONE, 100 },
    { "A8CC_dirty_bdc0",     "battle_k2.bin.gz",    0x8038A8CC, 0, 0, s_a8cc_bdc0, ad_A8CC, RET_NONE, 100 },
    { "A8CC_dirty_slot0",    "battle_k2.bin.gz",    0x8038A8CC, 0, 0, s_a8cc_slot0, ad_A8CC, RET_NONE, 100 },
    { "A8CC_dirty_bdc81",    "battle_k2.bin.gz",    0x8038A8CC, 0, 0, s_a8cc_bdc81, ad_A8CC, RET_NONE, 100 },
    { "A95C_p0",             "battle_k2.bin.gz",    0x8038A95C, 0, 0, s_a95c_p0, ad_A95C, RET_NONE },
    { "A95C_p1",             "battle_k3.bin.gz",    0x8038A95C, 0, 0, s_a95c_p1, ad_A95C, RET_NONE },
    { "AA14_p0",             "battle_k2.bin.gz",    0x8038AA14, 0, 0, s_p0, ad_AA14, RET_NONE },
    { "AA14_live_handle",    "battle_k3.bin.gz",    0x8038AA14, 0, 0, s_aa14_live, ad_AA14, RET_NONE },
    { "AA14_p1",             "fl_k4_007.bin.gz",    0x8038AA14, 0, 0, s_p1, ad_AA14, RET_NONE },
    { "C910_p0_busy",        "battle_k2.bin.gz",    0x8038C910, 0, 0, s_p0, ad_C910, RET_NONE },
    { "C910_p0_attach",      "battle_k2.bin.gz",    0x8038C910, 0, 0, s_c910_free0, ad_C910, RET_NONE },
    { "C910_p1_attach",      "battle_start.bin.gz", 0x8038C910, 0, 0, s_c910_free1, ad_C910, RET_NONE },
    { "908D0_battle",        "battle_k2.bin.gz",    0x803908D0, 0, 0, s_none, ad_908D0, RET_NONE },
    { "908D0_race",          "race_t1.bin.gz",      0x803908D0, 0, 0, s_none, ad_908D0, RET_NONE },
    { "9244C_battle",        "battle_k2.bin.gz",    0x8039244C, 0, 0, s_none, ad_9244C, RET_NONE },
    { "9244C_race",          "race_t1.bin.gz",      0x8039244C, 0, 0, s_none, ad_9244C, RET_NONE },
    { "D3C0_type350", "battle_start.bin.gz", 0x8010D3C0, 0, 0, s_pick350, ad_D3C0, RET_NONE },
    { "D3C0_type351", "battle_start.bin.gz", 0x8010D3C0, 0, 0, s_pick351, ad_D3C0, RET_NONE },
    { "D3C0_type352", "battle_start.bin.gz", 0x8010D3C0, 0, 0, s_pick352, ad_D3C0, RET_NONE },
    { "D3C0_type353", "battle_start.bin.gz", 0x8010D3C0, 0, 0, s_pick353, ad_D3C0, RET_NONE },
    { "D3C0_type354", "battle_start.bin.gz", 0x8010D3C0, 0, 0, s_pick354, ad_D3C0, RET_NONE },
    { "D3C0_type355", "battle_start.bin.gz", 0x8010D3C0, 0, 0, s_pick355, ad_D3C0, RET_NONE },
    { "D3C0_type356", "battle_start.bin.gz", 0x8010D3C0, 0, 0, s_pick356, ad_D3C0, RET_NONE },
    { "D3C0_type357", "battle_start.bin.gz", 0x8010D3C0, 0, 0, s_pick357, ad_D3C0, RET_NONE },
    { "D3C0_type358", "battle_start.bin.gz", 0x8010D3C0, 0, 0, s_pick358, ad_D3C0, RET_NONE },
    { "D3C0_type359", "battle_start.bin.gz", 0x8010D3C0, 0, 0, s_pick359, ad_D3C0, RET_NONE },
    { "D3C0_type360", "battle_start.bin.gz", 0x8010D3C0, 0, 0, s_pick360, ad_D3C0, RET_NONE },
    { "D3C0_type_other",     "battle_start.bin.gz", 0x8010D3C0, 0, 0, s_pick_bad, ad_D3C0, RET_NONE },
    { "D3C0_same_weapon",    "battle_k2.bin.gz",    0x8010D3C0, 0, 0, s_pick_same, ad_D3C0, RET_NONE },
    { "D3C0_untouched",      "battle_start.bin.gz", 0x8010D3C0, 0, 0, s_pick_idle, ad_D3C0, RET_NONE },
    { "D3C0_blocked_E8",     "battle_start.bin.gz", 0x8010D3C0, 0, 0, s_pick_e8, ad_D3C0, RET_NONE },
    { "C7F4_plain",          "battle_start.bin.gz", 0x8010C7F4, 0, 0, s_mine_plain, ad_C7F4, RET_NONE },
    { "C7F4_shield_front",   "battle_start.bin.gz", 0x8010C7F4, 0, 0, s_mine_front, ad_C7F4, RET_NONE },
    { "C7F4_shield_back",    "battle_k2.bin.gz",    0x8010C7F4, 0, 0, s_mine_back, ad_C7F4, RET_NONE },
    { "C7F4_dead_car",       "battle_start.bin.gz", 0x8010C7F4, 0, 0, s_mine_dead, ad_C7F4, RET_NONE },
    { "90D38_natural",       "battle_start.bin.gz", 0x80390D38, 0, 0, s_none, ad_90D38, RET_NONE },
    { "90D38_expire",        "battle_k2.bin.gz",    0x80390D38, 0, 0, s_d38_exp, ad_90D38, RET_NONE },
    { "90D38_taken",         "battle_k3.bin.gz",    0x80390D38, 0, 0, s_d38_taken, ad_90D38, RET_NONE },
    { "90B10_natural",       "battle_start.bin.gz", 0x80390B10, 0, 0, s_none, ad_90B10, RET_NONE },
    { "90B10_expire",        "battle_k2.bin.gz",    0x80390B10, 0, 0, s_b10_exp, ad_90B10, RET_NONE },
    { "90B10_taken",         "battle_k7.bin.gz",    0x80390B10, 0, 0, s_b10_taken, ad_90B10, RET_NONE },
    { "90F60_natural",       "battle_k2.bin.gz",    0x80390F60, 0, 0, s_none, ad_90F60, RET_NONE },
    { "90F60_fadein",        "battle_start.bin.gz", 0x80390F60, 0, 0, s_f60_a1, ad_90F60, RET_NONE },
    { "90F60_fadein_wrap",   "battle_start.bin.gz", 0x80390F60, 0, 0, s_f60_a1low, ad_90F60, RET_NONE },
    { "90F60_fadein_done",   "battle_k1.bin.gz",    0x80390F60, 0, 0, s_f60_a1done, ad_90F60, RET_NONE },
    { "90F60_fadeout",       "battle_k3.bin.gz",    0x80390F60, 0, 0, s_f60_a2, ad_90F60, RET_NONE },
    { "90F60_steady",        "battle_k7.bin.gz",    0x80390F60, 0, 0, s_f60_a3, ad_90F60, RET_NONE },
    { "9133C_keep",          "battle_start.bin.gz", 0x8039133C, 0, 0, s_p1, ad_9133C, RET_NONE },
    { "9133C_alloc",         "battle_k2.bin.gz",    0x8039133C, 0, 0, s_p0, ad_9133C, RET_NONE },
    { "9133C_keep_k7",       "battle_k7.bin.gz",    0x8039133C, 0, 0, s_p1, ad_9133C, RET_NONE },
    { "93518_k2",            "battle_k2.bin.gz",    0x80393518, 0, 0, s_dl, ad_93518, RET_V0 },
    { "93518_edit1",         "battle_start.bin.gz", 0x80393518, 0, 0, s_ammo_hud, ad_93518, RET_V0 },
    { "93518_edit2",         "battle_k3.bin.gz",    0x80393518, 0, 0, s_ammo_hud2, ad_93518, RET_V0 },
    { "925D0_guarded",       "battle_k2.bin.gz",    0x803925D0, 0, 0, s_dl, ad_925D0, RET_NONE },
    { "925D0_battle",        "battle_k2.bin.gz",    0x803925D0, 0, 0, s_925d0_6, ad_925D0, RET_NONE },
    { "925D0_gm4",           "battle_start.bin.gz", 0x803925D0, 0, 0, s_925d0_4, ad_925D0, RET_NONE },
    { "925D0_race",          "race_t1.bin.gz",      0x803925D0, 0, 0, s_925d0_0, ad_925D0, RET_NONE },
    { "936A8_k2",            "battle_k2.bin.gz",    0x803936A8, 0, 0, s_dl, ad_936A8, RET_V0 },
    { "936A8_flying",        "battle_start.bin.gz", 0x803936A8, 0, 0, s_score_fly, ad_936A8, RET_V0 },
    { "936A8_three_players", "battle_start.bin.gz", 0x803936A8, 0, 0, s_score_3p, ad_936A8, RET_V0 },
    { "936A8_retire",        "battle_k3.bin.gz",    0x803936A8, 0, 0, s_score_retire, ad_936A8, RET_V0 },
    { 0 }
};

/* ---------------- static checks ---------------- */
static const uint32_t g_empty[] = {
    0x8038A400, 0x8038CB10, 0x8038CB18, 0x8038F560, 0x8038FCD8,
    0x80390B00, 0x80390B08, 0x80391640, 0x80391648, 0x803925C8,
};

int run_static_checks(const char *fixdir, const char *only)
{
    if (only && !strstr("EMPTY_functions", only)) return 0;
    char path[1024];
    snprintf(path, sizeof path, "%s/ovl2_image.bin", fixdir);
    FILE *f = fopen(path, "rb");
    if (!f) { printf("SKIP EMPTY_functions (ovl2_image.bin missing)\n"); return 0; }
    static uint8_t img[43888];
    size_t n = fread(img, 1, sizeof img, f);
    fclose(f);
    if (n != sizeof img) { printf("FAIL EMPTY_functions short image\n"); return 1; }
    int bad = 0;
    for (size_t i = 0; i < sizeof g_empty / sizeof g_empty[0]; i++) {
        uint32_t o = g_empty[i] - 0x8038A400u;
        uint32_t w0 = (uint32_t)img[o] << 24 | img[o+1] << 16 | img[o+2] << 8 | img[o+3];
        uint32_t w1 = (uint32_t)img[o+4] << 24 | img[o+5] << 16 | img[o+6] << 8 | img[o+7];
        if (w0 != 0x03E00008u || w1 != 0) { printf("FAIL EMPTY 0x%08X = %08X %08X\n", g_empty[i], w0, w1); bad = 1; }
    }
    if (!bad) printf("PASS %-28s 10 x `jr ra; nop` == void f(void){}\n", "EMPTY_functions");
    return bad;
}
