/* cases3.c — differential cases for the per-player weapon HUD callback
 * 0x8038AA8C (battle_hud3.c, docs/068). Rules as cases.c / cases2.c: real
 * battle dumps; "edit:" setups are documented state edits applied
 * identically to REF and CAND; captured cases run the game's own dispatcher
 * 0x800B0180 (per-frame, a1 = 1) or 0x800B1F44 (teardown, a1 = 0) up to
 * its k-th call of the target.
 * Adapter: sp = REF frame (r29 - 0x88). */
#include "cases.h"
#include "../src/battle.h"
#include "../src/bx_mem.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

#define PL(i) (0x80152818u + 0x3B8u * (uint32_t)(i))
#define REC(i) (PL(i) + 0x2F0u)
#define ST(i) (0x80399118u + (uint32_t)(i))
#define L0(i) (0x80399550u + 0x148u * (uint32_t)(i))
#define L1(i) (0x80399120u + 0x10Cu * (uint32_t)(i))

static CandRet ad_AA8C(MipsCpu *c)
{
    b_8038AA8C_player_hud(R32(c, 4), (s32)R32(c, 5), R32(c, 29) - 0x88);
    return (CandRet){ 0, 0 };
}

/* call for player p with alive flag a */
static void call(MipsCpu *c, int p, int a) { cpu_set_args(c, REC(p), (uint32_t)a, 0, 0); }
/* weapon w, HUD state s, viewport bytes */
static void wpn(int p, int w, int s) { WU8(PL(p) + 0x384, (uint32_t)w); WU8(ST(p), (uint32_t)s); }
static void view(int p, int v, int n) { WU8(PL(p) + 0x35C, (uint32_t)v); WU8(PL(p) + 0x35D, (uint32_t)n); }

/* ---- natural states ---- */
static void s_p0(MipsCpu *c) { call(c, 0, 1); }
static void s_p1(MipsCpu *c) { call(c, 1, 1); }
/* ---- release paths ---- */
static void s_rel0(MipsCpu *c) { wpn(0, 0, 0); call(c, 0, 0); }
static void s_rel1(MipsCpu *c) { wpn(0, 1, 1); call(c, 0, 0); }
static void s_rel2(MipsCpu *c) { call(c, 0, 0); }                         /* state 2: nothing to release */
static void s_dead(MipsCpu *c) { wpn(1, 0, 0); WU8(0x8014A250u + 0x808u + 0x640u, 1); call(c, 1, 1); }
static void s_hi(MipsCpu *c)   { call(c, 0, 0x10000); }                   /* a1 = 0x10000: (s16) == 0 -> release */
/* ---- colour / visibility ---- */
static void s_alpha_lo(MipsCpu *c) { WU32(PL(0) + 0x38C, 1); WU8(PL(0) + 0x3A1, 0x12); call(c, 0, 1); }
static void s_alpha_hi(MipsCpu *c) { WU32(PL(0) + 0x38C, 0x81); WU8(PL(0) + 0x3A1, 0x90); call(c, 0, 1); }
static void s_view0(MipsCpu *c) { view(0, 0, 0); call(c, 0, 1); }
static void s_view1(MipsCpu *c) { view(1, 1, 1); call(c, 1, 1); }       /* weapon 8: hidden regardless */
static void s_viewneg(MipsCpu *c) { view(0, 0xFF, 0); call(c, 0, 1); }
static void s_view3(MipsCpu *c) { view(0, 3, 1); call(c, 0, 1); }
/* ---- weapon changes (state differs from weapon) ---- */
static void s_chg(MipsCpu *c, int w, int s) { wpn(0, w, s); call(c, 0, 1); }
static void s_c0(MipsCpu *c) { s_chg(c, 0, 8); }
static void s_c0v(MipsCpu *c) { view(0, 0, 1); s_chg(c, 0, 8); }
static void s_c1(MipsCpu *c) { s_chg(c, 1, 8); }
static void s_c1v(MipsCpu *c) { view(0, 0, 0); s_chg(c, 1, 2); }
static void s_c2(MipsCpu *c) { s_chg(c, 2, 8); }
static void s_c3(MipsCpu *c) { s_chg(c, 3, 2); }
static void s_c4(MipsCpu *c) { s_chg(c, 4, 0); }        /* releases kind-0 markers */
static void s_c5(MipsCpu *c) { s_chg(c, 5, 1); }        /* releases kind-1 markers */
static void s_c6(MipsCpu *c) { s_chg(c, 6, 8); }
static void s_c7(MipsCpu *c) { s_chg(c, 7, 8); }
static void s_c8(MipsCpu *c) { s_chg(c, 8, 3); }        /* weapon 8: switch returns */
/* weapon >= 9: icon id is whatever sp+0x80 holds (ROM reads it unwritten) */
static void s_c9(MipsCpu *c) { s_chg(c, 9, 8); WU32(R32(c, 29) - 0x88 + 0x80, 0xDC); }
static void s_c0_p1(MipsCpu *c) { wpn(1, 0, 8); view(1, 1, 0); call(c, 1, 1); }
static void s_c1_p1(MipsCpu *c) { wpn(1, 1, 8); call(c, 1, 1); }
/* ---- steady state 1 (kind-1 markers; state built first by the ROM itself) ---- */
static void build(MipsCpu *c, int p, int w)
{
    MipsCpu t = *c;
    wpn(p, w, 8);
    cpu_set_args(&t, REC(p), 1, 0, 0);
    mipsi_call(&t, 0x8038AA8Cu, 50000000ull);
}
static void dirty(uint32_t r, int n) { for (int k = 0; k < n; k++) WF32(r + 0x38 + 0x30u * (uint32_t)k, 1234.5f + (float)k); }
static void s_s1(MipsCpu *c) { build(c, 0, 1); dirty(L1(0), 5); call(c, 0, 1); }
static void s_s1_fire(MipsCpu *c) { build(c, 0, 1); WU8(PL(0) + 0x3A0, 5); call(c, 0, 1); }
static void s_s1_fire_v(MipsCpu *c) { build(c, 0, 1); WU8(PL(0) + 0x3A0, 9); view(0, 0, 0); call(c, 0, 1); }
static void s_s1_flash(MipsCpu *c) { build(c, 0, 1); WU32(L1(0) + 0x104, 1); WF32(L1(0) + 0x108, -1.0f); call(c, 0, 1); }
/* edit: RNG state 0x8011735C (LCG of 0x8008B2E4) such that rand(4) = 3.5 ->
 * marker index 4, whose successor wraps to index 1 */
static void s_s1_wrap(MipsCpu *c) { build(c, 0, 1); WU8(PL(0) + 0x3A0, 5); WU32(0x8011735Cu, 0x2C77A683u); call(c, 0, 1); }
static void s_s1_fire_noview(MipsCpu *c) { build(c, 0, 1); WU8(PL(0) + 0x3A0, 5); view(0, 0xFF, 0); call(c, 0, 1); }
static void s_s0_fire_noview(MipsCpu *c) { build(c, 0, 0); WU8(PL(0) + 0x3A0, 5); view(0, 0xFE, 0); call(c, 0, 1); }
static void s_s1_expire(MipsCpu *c) { build(c, 0, 1); WU32(L1(0) + 0x104, 1); WF32(L1(0) + 0x108, 0.5f); call(c, 0, 1); }
static void s_s1_expire_fire(MipsCpu *c) { build(c, 0, 1); WU32(L1(0) + 0x104, 7); WF32(L1(0) + 0x108, 0.03f); WU8(PL(0) + 0x3A0, 6); view(0, 0, 1); call(c, 0, 1); }
/* ---- steady state 0 (kind-0 ring markers) ---- */
static void s_s0(MipsCpu *c) { build(c, 0, 0); dirty(L0(0), 5); WF32(L0(0) + 0x12C, -7.0f); call(c, 0, 1); }
static void s_s0_idle(MipsCpu *c) { build(c, 0, 0); WU8(L0(0) + 0x138, 0xFF); dirty(L0(0), 2); call(c, 0, 1); }
static void s_s0_step(MipsCpu *c) { build(c, 0, 0); WU8(L0(0) + 0x138, 1); WU8(L0(0) + 0x139, 2); WF32(L0(0) + 0x140, 0.001f); call(c, 0, 1); }
static void s_s0_wrap(MipsCpu *c) { build(c, 0, 0); WU8(L0(0) + 0x138, 2); WU8(L0(0) + 0x139, 4); WF32(L0(0) + 0x140, 0.0f); call(c, 0, 1); }
static void s_s0_end(MipsCpu *c) { build(c, 0, 0); WU8(L0(0) + 0x138, 4); WF32(L0(0) + 0x140, -1.0f); call(c, 0, 1); }
static void s_s0_wait(MipsCpu *c) { build(c, 0, 0); WU8(L0(0) + 0x138, 0); WF32(L0(0) + 0x140, 1.0f); call(c, 0, 1); }
static void s_s0_flash(MipsCpu *c) { build(c, 0, 0); WU16(L0(0) + 0x13A, 1); WF32(L0(0) + 0x144, 0.0f); call(c, 0, 1); }
static void s_s0_flash_end(MipsCpu *c) { build(c, 0, 0); WU16(L0(0) + 0x13A, 0x100); WF32(L0(0) + 0x144, 0.07f); call(c, 0, 1); }
static void s_s0_fire(MipsCpu *c) { build(c, 0, 0); WU8(PL(0) + 0x3A0, 5); call(c, 0, 1); }
static void s_s0_fire_v(MipsCpu *c) { build(c, 0, 0); WU8(PL(0) + 0x3A0, 0x7F); view(0, 0, 0); call(c, 0, 1); }
static void s_s0_fire_v1(MipsCpu *c) { build(c, 1, 0); WU8(PL(1) + 0x3A0, 5); view(1, 1, 1); call(c, 1, 1); }
static void s_s0_two(MipsCpu *c) { build(c, 0, 0); { MipsCpu t = *c; cpu_set_args(&t, REC(0), 1, 0, 0); mipsi_call(&t, 0x8038AA8Cu, 50000000ull); } WU16(L0(0) + 0x13A, 1); call(c, 0, 1); }
/* ---- player 2 (record stride exercised: every per-player address) ---- */
static void s_p1_s1_fire(MipsCpu *c) { build(c, 1, 1); WU8(PL(1) + 0x3A0, 5); view(1, 1, 0); WU32(0x8011735Cu, 0x2C77A683u); call(c, 1, 1); }
static void s_p1_s1_expire(MipsCpu *c) { build(c, 1, 1); WU32(L1(1) + 0x104, 1); WF32(L1(1) + 0x108, 0.5f); dirty(L1(1), 5); call(c, 1, 1); }
static void s_p1_s1_flash(MipsCpu *c) { build(c, 1, 1); WU32(L1(1) + 0x104, 1); WF32(L1(1) + 0x108, -1.0f); call(c, 1, 1); }
static void s_p1_s0_step(MipsCpu *c) { build(c, 1, 0); WU8(L0(1) + 0x138, 1); WU8(L0(1) + 0x139, 2); WF32(L0(1) + 0x140, 0.001f); dirty(L0(1), 5); WF32(L0(1) + 0x12C, 9.0f); call(c, 1, 1); }
static void s_p1_s0_wrap(MipsCpu *c) { build(c, 1, 0); WU8(L0(1) + 0x138, 2); WU8(L0(1) + 0x139, 4); WF32(L0(1) + 0x140, 0.0f); call(c, 1, 1); }
static void s_p1_s0_end(MipsCpu *c) { build(c, 1, 0); WU8(L0(1) + 0x138, 4); WF32(L0(1) + 0x140, -1.0f); call(c, 1, 1); }
static void s_p1_s0_flash(MipsCpu *c) { build(c, 1, 0); WU16(L0(1) + 0x13A, 1); WF32(L0(1) + 0x144, 0.0f); call(c, 1, 1); }
static void s_p1_s0_flash_end(MipsCpu *c) { build(c, 1, 0); WU16(L0(1) + 0x13A, 1); WF32(L0(1) + 0x144, 0.07f); call(c, 1, 1); }
static void s_p1_rel0(MipsCpu *c) { build(c, 1, 0); call(c, 1, 0); }
static void s_p1_rel1(MipsCpu *c) { build(c, 1, 1); call(c, 1, 0); }
static void s_p1_c4(MipsCpu *c) { build(c, 1, 0); wpn(1, 4, 0); call(c, 1, 1); }
static void s_p1_c5(MipsCpu *c) { build(c, 1, 1); WU8(PL(1) + 0x384, 5); call(c, 1, 1); }
static void s_p1_alpha(MipsCpu *c) { WU32(PL(1) + 0x38C, 1); WU8(PL(1) + 0x3A1, 0x2F); call(c, 1, 1); }
static void s_p1_c2(MipsCpu *c) { wpn(1, 2, 8); call(c, 1, 1); }
/* ---- main-image battle rules (battle_rules.c) ---- */
static CandRet ad_7E30(MipsCpu *c) { m_800F7E30_score_add((s32)R32(c, 4), (s32)R32(c, 5), (s32)R32(c, 6)); return (CandRet){ 0, 0 }; }
static CandRet ad_7E70(MipsCpu *c) { (void)c; m_800F7E70_score_reset(); return (CandRet){ 0, 0 }; }
static CandRet ad_C55E4(MipsCpu *c) { m_800C55E4_kill_credit((s32)R32(c, 4), (s32)R32(c, 5), (s32)R32(c, 6)); return (CandRet){ 0, 0 }; }
static void s_7e30_kill(MipsCpu *c) { cpu_set_args(c, 0, 1, 1, 0); }
static void s_7e30_neg(MipsCpu *c) { WU8(0x80149428u + 6, 3); cpu_set_args(c, 1, 2, 0xFFFFFFFEu, 0); }
static void s_7e30_wrap(MipsCpu *c) { WU8(0x80149428u + 15, 0x7F); cpu_set_args(c, 3, 3, 1, 0); }
static void s_7e30_hibits(MipsCpu *c) { cpu_set_args(c, 0x1302, 0xFF01, 5, 0); }   /* (s8) 2, 1 */
static void s_7e70(MipsCpu *c) { for (int i = 0; i < 16; i++) WU8(0x80149428u + (uint32_t)i, (uint32_t)(i * 7 + 1)); WU32(0x8015256Cu, 0xDEADBEEFu); WU8(0x80149438u, 0x55); WU8(0x80149427u, 0x66); (void)c; }
static void s_c55_battle(MipsCpu *c) { cpu_set_args(c, 0, 1, 1, 0); }
static void s_c55_mode4(MipsCpu *c) { WU32(0x8014A110u, 4); cpu_set_args(c, 1, 0, 1, 0); }
static void s_c55_race(MipsCpu *c) { WU32(0x8014A110u, 0); cpu_set_args(c, 0, 1, 1, 0); }
static void s_c55_mode5(MipsCpu *c) { WU32(0x8014A110u, 5); cpu_set_args(c, 0, 1, 1, 0); }
static void s_c55_neg(MipsCpu *c) { cpu_set_args(c, 0x101, 0x200, 0xFF, 0); }       /* (s8) 1, 0, -1 */
/* ---- coverage additions for docs/047 functions (docs/068 sec. 8) ---- */
static CandRet ad_E088x(MipsCpu *c) { b_8038E088_wrec_release_fx(R32(c, 17)); return (CandRet){ 0, 0 }; }
static void e088(MipsCpu *c, int kind) { uint32_t r = BU32(0x8039A530u); cpu_set_reg(c, 17, r); WU8(r + 6, (uint32_t)kind); }
static void s_e088_k9(MipsCpu *c) { e088(c, 9); }
static void s_e088_kFF(MipsCpu *c) { e088(c, 0xFF); }
static void s_e088_k0(MipsCpu *c) { e088(c, 0); }
static void s_e088_k1(MipsCpu *c) { e088(c, 1); }
static void s_e088_k4(MipsCpu *c) { e088(c, 4); }
static void s_e088_k6(MipsCpu *c) { e088(c, 6); }
static void s_e088_k8(MipsCpu *c) { e088(c, 8); }
static CandRet ad_914B4x(MipsCpu *c) { b_803914B4_hit_event((s32)R32(c, 4), (s32)R32(c, 5), (s32)R32(c, 6)); return (CandRet){ 0, 0 }; }
static void s_hit_neg_flag_pos(MipsCpu *c) { WU8(0x80146130u, 1); WU8(PL(0) + 0x3A3, 2); cpu_set_args(c, 0, 1, 0xFFFFFFFFu, 0); }
static void s_hit_neg_flag_zero(MipsCpu *c) { WU8(0x80146130u, 1); WU8(PL(1) + 0x3A3, 0); cpu_set_args(c, 1, 0, 0xFFFFFFFEu, 0); }
static void s_hit_neg_flag_neg(MipsCpu *c) { WU8(0x80146130u, 3); WU8(PL(0) + 0x3A3, 0x80); cpu_set_args(c, 0, 1, 0xFFFFFFFFu, 0); }
static void s_hit_neg_noflag(MipsCpu *c) { WU8(0x80146130u, 0); cpu_set_args(c, 1, 0, 0xFFFFFFF0u, 0); }
static void s_hit_wrap(MipsCpu *c) { WU8(0x80395ED0u, 3); cpu_set_args(c, 1, 0, 2, 0); }
static void s_hit_4view(MipsCpu *c) { WU16(0x80151AD0u, 3); WU8(0x80395ED0u, 2); cpu_set_args(c, 0x100, 0x201, 1, 0); }
/* pickup respawners: table 0x80399AE0 (see battle_main.c) */
#define PT 0x80399AE0u
#define SEED3 0xEC77A683u
static uint32_t pslot(int i) { return BU32(PT + 0x10) + 8u * (uint32_t)i; }
static void resp_wait_still(uint32_t toff, uint32_t soff)   /* live pickup not taken: early return */
{ uint32_t o = BU32(pslot(BS8(PT + soff))); WF32(PT + toff, -2.0f); WU8(o + 4, BU8(o + 4) | 2u); }
static void resp_taken_rot(uint32_t toff, uint32_t soff, int marker)  /* several slots carry the marker */
{ uint32_t o = BU32(pslot(BS8(PT + soff))); WF32(PT + toff, -2.0f); WU8(o + 4, BU8(o + 4) & ~2u);
  WU16(pslot(0) + 4, (uint32_t)marker); WU16(pslot(3) + 4, (uint32_t)marker); WU16(pslot(BS8(PT) - 1) + 4, (uint32_t)marker); }
static void resp_probe_wrap(uint32_t toff, int marker)       /* only slot 0 eligible: probe wraps */
{ int n = BS8(PT); WF32(PT + toff, 0.001f); for (int i = 0; i < n; i++) { WU16(pslot(i) + 6, 0); WU16(pslot(i) + 4, 1); }
  WU16(pslot(0) + 6, 1); WU16(pslot(n - 1) + 6, 1); WU16(pslot(n - 1) + 4, (uint32_t)marker);
  WU32(0x8011735Cu, 0x2C77A683u); }
/* probe from slot 3 (designed LCG seed: rand(8) = 3.0): 3, 4 ineligible,
 * 5 carries the marker, 6 is taken */
static void resp_probe_walk(uint32_t toff, int marker, uint32_t seed)
{ int n = BS8(PT); WF32(PT + toff, 0.001f); for (int i = 0; i < n; i++) { WU16(pslot(i) + 6, 1); WU16(pslot(i) + 4, 1); }
  WU16(pslot(3) + 6, 0); WU16(pslot(4) + 6, 2); WU16(pslot(5) + 4, (uint32_t)marker); WU32(0x8011735Cu, seed); }
static void resp_running(uint32_t toff) { WF32(PT + toff, 30.0f); }
static void s_d38_wait(MipsCpu *c) { (void)c; resp_wait_still(4, 1); }
static void s_d38_rot(MipsCpu *c) { (void)c; resp_taken_rot(4, 1, 4); }
static void s_d38_wrap(MipsCpu *c) { (void)c; resp_probe_wrap(4, 4); }
static void s_d38_walk(MipsCpu *c) { (void)c; resp_probe_walk(4, 4, SEED3); }
static void s_b10_walk(MipsCpu *c) { (void)c; resp_probe_walk(0xC, 3, SEED3); }
static void s_d38_empty(MipsCpu *c) { (void)c; resp_taken_rot(4, 1, 4); WU8(PT, 0); }
static void s_b10_empty(MipsCpu *c) { (void)c; resp_taken_rot(0xC, 2, 3); WU8(PT, 0); }
static void s_d38_run(MipsCpu *c) { (void)c; resp_running(4); }
static void s_b10_wait(MipsCpu *c) { (void)c; resp_wait_still(0xC, 2); }
static void s_b10_rot(MipsCpu *c) { (void)c; resp_taken_rot(0xC, 2, 3); }
static void s_b10_wrap(MipsCpu *c) { (void)c; resp_probe_wrap(0xC, 3); }
static void s_b10_run(MipsCpu *c) { (void)c; resp_running(0xC); }
static CandRet ad_90F60x(MipsCpu *c) { (void)c; b_80390F60_pickups_frame(); return (CandRet){ 0, 0 }; }
static void s_f60_wait(MipsCpu *c) { (void)c; resp_wait_still(8, 3); }
static void s_f60_rot(MipsCpu *c) { (void)c; resp_taken_rot(8, 3, 2); }
static void s_f60_wrap(MipsCpu *c) { (void)c; resp_probe_wrap(8, 2); }
static void s_f60_walk(MipsCpu *c) { (void)c; resp_probe_walk(8, 2, SEED3); }
static void s_f60_empty(MipsCpu *c) { (void)c; resp_taken_rot(8, 3, 2); WU8(PT, 0); }
static void s_f60_noplayers(MipsCpu *c) { (void)c; WU16(0x8014A108u, 0); resp_running(8); }
static void s_f60_out_clamp(MipsCpu *c) { (void)c; WU32(PL(0) + 0x38C, 0x11); WU8(PL(0) + 0x3A2, 2); WF32(PL(0) + 0x3A8, 0.5f); WU8(PL(0) + 0x3A1, 0xFC); WU8(PL(0) + 0x3A0, 0); resp_running(8); }
static void s_f60_out_done(MipsCpu *c) { (void)c; WU32(PL(1) + 0x38C, 0x5); WU8(PL(1) + 0x3A2, 0x7F); WF32(PL(1) + 0x3A8, -0.5f); WU8(PL(1) + 0x3A0, 9); resp_running(8); }
static void s_f60_count(MipsCpu *c) { (void)c; WU8(PL(0) + 0x3A0, 7); WU8(PL(1) + 0x3A0, 0x80); resp_running(8); }
static CandRet ad_F938x(MipsCpu *c) { b_8038F938_status_fx(R32(c, 18), R32(c, 19), (s32)R32(c, 21)); return (CandRet){ 0, 0 }; }
#define P0 PL(0)
static void f938(MipsCpu *c, uint32_t st, float t4, float t8, float sc)
{
    WU32(P0 + 0x38C, st); WF32(P0 + 0x390, t4); WF32(P0 + 0x394, t8); WF32(P0 + 0x398, sc);
    cpu_set_reg(c, 18, P0); cpu_set_reg(c, 19, 0x8014A250u + 0x808u * (uint32_t)BS8(P0 + 0x35B));
    cpu_set_reg(c, 16, P0 + 0x38C); cpu_set_reg(c, 21, (uint32_t)BS8(P0 + 0x35B));
}
static uint32_t car0(void) { return 0x8014A250u + 0x808u * (uint32_t)BS8(P0 + 0x35B); }
static void s_f938_armfade(MipsCpu *c) { f938(c, 1 | 2 | 4, 2.0f, 4.0f, 0.6f); WU8(P0 + 0x3A2, 2); WU8(P0 + 0x3A1, 0x22); }
static void s_f938_armdead(MipsCpu *c) { f938(c, 1, 5.0f, 0.0f, 0.0f); WU8(P0 + 0x3A2, 0); WU8(car0() + 0x640, 1); }
static void s_f938_bubdead(MipsCpu *c) { f938(c, 2 | 4, 0.0f, 3.0f, 0.6f); WU8(car0() + 0x640, 1); WU32(0x80394F90u + 52u * (uint32_t)BS8(P0 + 0x35B), 7); }
static void s_f938_alpha_hi(MipsCpu *c) { f938(c, 1 | 2 | 4, 2.0f, 4.0f, 0.6f); WU8(P0 + 0x3A2, 2); WU8(P0 + 0x3A1, 0x9A); WU32(0x80394F90u + 52u * (uint32_t)BS8(P0 + 0x35B), 9); }
static void s_f938_shrink_more(MipsCpu *c) { f938(c, 2 | 0x10, 0.0f, -1.0f, 3.0f); WU32(0x80394F90u + 52u * (uint32_t)BS8(P0 + 0x35B), 11); }
static void s_f938_grow_step(MipsCpu *c) { f938(c, 2 | 8, 0.0f, -0.5f, 0.05f); WU32(0x80394F90u + 52u * (uint32_t)BS8(P0 + 0x35B), 5); }
static void s_f938_none(MipsCpu *c) { f938(c, 0, 0.0f, 0.0f, 0.0f); }
static CandRet ad_925D0x(MipsCpu *c) { (void)c; b_803925D0_hud_setup(); return (CandRet){ 0, 0 }; }
static void hs(int gm, int nv, int np) { WU32(0x80395ED4u, 0); WU32(0x8014A110u, (uint32_t)gm); WU16(0x80151AD0u, (uint32_t)nv); WU16(0x8014A108u, (uint32_t)np); WU32(0x80149438u, 0x807C0000u); }
static void s_hs_4_1(MipsCpu *c) { (void)c; hs(4, 1, 1); }
static void s_hs_4_2(MipsCpu *c) { (void)c; hs(4, 2, 2); }
static void s_hs_4_3(MipsCpu *c) { (void)c; hs(4, 3, 3); }
static void s_hs_4_4_0(MipsCpu *c) { (void)c; hs(4, 4, 0); }
static void s_hs_7(MipsCpu *c) { (void)c; hs(7, 2, 2); }
static CandRet ad_D798x(MipsCpu *c)
{
    b_8038D798_radial_damage(R32(c, 4), R32(c, 5), (s32)R32(c, 6), u2f(R32(c, 7)), (s32)cpu_stack_word(c, 0x10));
    return (CandRet){ 0, 0 };
}
static void blast_on_p1(MipsCpu *c, float r2) { uint32_t o = PL(1) + 8; cpu_set_args(c, o, o, 0, f2u(r2)); cpu_stack_arg(c, 0, 1600); }
static void s_d798_dead(MipsCpu *c) { WU8(0x8014A250u + 0x808u * (uint32_t)BS8(PL(1) + 0x35B) + 0x640, 1); blast_on_p1(c, 250000.0f); }
static void s_d798_inactive(MipsCpu *c) { WU8(PL(1) + 0x308, 0); blast_on_p1(c, 250000.0f); }
static void s_d798_excluded(MipsCpu *c) { WU8(PL(1) + 0x359, 1); blast_on_p1(c, 250000.0f); }
static void s_d798_tiny(MipsCpu *c) { blast_on_p1(c, 0.0f); }                      /* nobody inside r^2 = 0 */
static void s_d798_nobody(MipsCpu *c) { WU16(0x801543CAu, 0); blast_on_p1(c, 400.0f); }
static void s_d798_one(MipsCpu *c) { WU16(0x801543CAu, 1); blast_on_p1(c, 1e7f); cpu_set_args(c, PL(1) + 8, PL(1) + 8, 1, f2u(1e7f)); }
/* batch 13 (lane C): designed D798 states (docs/097). The blast origin sits
 * off P1 (fractional weight w), source player 0, magnitude 1600:
 *  - exact boundary: radius_sq set to the d2 the ROM computes (same binary32
 *    operation order), so `d2 < r2` is false (no damage) — and r2 one ulp up;
 *  - shielded P1 (kind 5): endpoint along P1's matrix row 2 (blast ahead,
 *    |angle| 0 -> 0.35 damage) and against it (|angle| pi -> full damage), and
 *    along row 0 (|angle| pi/2 > 1.35 -> full);
 *  - no players with the blast on P0 (do-while body not entered). */
static float d798_d2(uint32_t o, uint32_t t)
{
    float dx = BF32(o) - BF32(t + 8), dy = BF32(o + 4) - BF32(t + 12), dz = BF32(o + 8) - BF32(t + 16);
    return dz * dz + (dx * dx + dy * dy);
}
static void d798_off(MipsCpu *c, int who, float r2, uint32_t endp)
{
    uint32_t v = 0x80820000u, t = PL(who);
    WF32(v, BF32(t + 8) + 3.0f); WF32(v + 4, BF32(t + 12) + 1.0f); WF32(v + 8, BF32(t + 16) - 4.0f);
    cpu_set_args(c, v, endp ? endp : v, 0, f2u(r2)); cpu_stack_arg(c, 0, 1600);
}
static void s_d798_edge(MipsCpu *c)  { d798_off(c, 1, 0.0f, 0); cpu_set_reg(c, 7, f2u(d798_d2(0x80820000u, PL(1)))); }
static void s_d798_edge1(MipsCpu *c) { d798_off(c, 1, 0.0f, 0); cpu_set_reg(c, 7, f2u(d798_d2(0x80820000u, PL(1))) + 1); }
static void s_d798_mid(MipsCpu *c)   { d798_off(c, 1, 100.0f, 0); }
static void d798_shield(MipsCpu *c, int row, float k)
{
    uint32_t e = 0x80820010u, m = PL(1) + 0x2C + 12u * (uint32_t)row;
    WU8(PL(1) + 0x384, 5);
    d798_off(c, 1, 100.0f, e);
    WF32(e, BF32(0x80820000u) + k * BF32(m)); WF32(e + 4, BF32(0x80820004u) + k * BF32(m + 4)); WF32(e + 8, BF32(0x80820008u) + k * BF32(m + 8));
}
static void s_d798_shfwd(MipsCpu *c)  { d798_shield(c, 2, 10.0f); }
static void s_d798_shback(MipsCpu *c) { d798_shield(c, 2, -10.0f); }
static void s_d798_shside(MipsCpu *c) { d798_shield(c, 0, 10.0f); }
static void s_d798_none0(MipsCpu *c)  { WU16(0x801543CAu, 0); d798_off(c, 0, 1e6f, 0); cpu_set_reg(c, 6, 1); }
static void s_d798_p0(MipsCpu *c)     { d798_off(c, 0, 1e6f, 0); cpu_set_reg(c, 6, 1); }
/* (batch 13, mutation wave 2): P1's last-hit word poisoned (0x5A5A) so a call
 * with amount 0 is visible (the d2 == r2 edge); the shielded P1 at the blast
 * centre (w == 1 exactly) with magnitude 20 / 1441797, the two smallest
 * magnitudes where trunc(mag * 0.35f) differs from one ulp below / above
 * 0.35f; player count 1 with only P1 in range (P0 moved 1000 up); and the
 * blast direction 1.3495 / 1.3505 rad off P1's forward in a frame pitched
 * 0.5 rad (P1's matrix replaced), so a wrong y or z component moves the
 * angle across the 1.35 limit. */
static void s_d798_edge_lh(MipsCpu *c) { WU16(PL(1) + 0x388, 0x5A5Au); s_d798_edge(c); }
static void d798_centre(MipsCpu *c, int mag)
{
    uint32_t v = 0x80820000u, e = 0x80820010u, t = PL(1), m = t + 0x2C + 24u;
    WU8(t + 0x384, 5); WU16(t + 0x386, 800);
    WF32(v, BF32(t + 8)); WF32(v + 4, BF32(t + 12)); WF32(v + 8, BF32(t + 16));
    WF32(e, BF32(v) + 10.0f * BF32(m)); WF32(e + 4, BF32(v + 4) + 10.0f * BF32(m + 4)); WF32(e + 8, BF32(v + 8) + 10.0f * BF32(m + 8));
    cpu_set_args(c, v, e, 0, f2u(100.0f)); cpu_stack_arg(c, 0, (uint32_t)mag);
}
static void s_d798_k20(MipsCpu *c)  { d798_centre(c, 20); }
static void s_d798_kbig(MipsCpu *c) { d798_centre(c, 1441797); }
static void s_d798_cnt1(MipsCpu *c)
{
    WU16(0x801543CAu, 1); WF32(PL(0) + 12, BF32(PL(0) + 12) + 1000.0f);
    WU16(PL(1) + 0x386, 800); blast_on_p1(c, 400.0f);
}
static void d798_ang(MipsCpu *c, float want)
{
    uint32_t v = 0x80820000u, e = 0x80820010u, t = PL(1);
    float a = atanf(cosf(0.5f) * tanf(want)), cs = cosf(0.5f), sn = sinf(0.5f);
    const float M[9] = { 1, 0, 0, 0, cs, -sn, 0, sn, cs };
    for (int k = 0; k < 9; k++) WF32(t + 0x2C + 4u * (uint32_t)k, M[k]);
    WU8(t + 0x384, 5); WU16(t + 0x386, 800);
    WF32(v, BF32(t + 8) + 1.0f); WF32(v + 4, BF32(t + 12)); WF32(v + 8, BF32(t + 16));
    WF32(e, BF32(v) + 10.0f * sinf(a)); WF32(e + 4, BF32(v + 4)); WF32(e + 8, BF32(v + 8) + 10.0f * cosf(a));
    cpu_set_args(c, v, e, 0, f2u(100.0f)); cpu_stack_arg(c, 0, 1600);
}
static void s_d798_ain(MipsCpu *c)  { d798_ang(c, 1.3495f); }
static void s_d798_aout(MipsCpu *c) { d798_ang(c, 1.3505f); }
static void s_d798_aneg(MipsCpu *c) { d798_ang(c, -1.3495f); }
static CandRet ad_D498x(MipsCpu *c) { b_8038D498_sonic_ring(R32(c, 18)); return (CandRet){ 0, 0 }; }
/* kind-7 ring record (battle_k7 has one live); P2 placed 3 units off the ring
 * centre; radius r = table 0x8012E70C[handle * 17] edited per tier */
static void ring(MipsCpu *c, float r)
{
    uint32_t rec = BU32(0x8039A530u), o = BU32(rec + 0x60);
    WF32(PL(1) + 8, BF32(o + 0x2C) + 3.0f); WF32(PL(1) + 12, BF32(o + 0x30) + 1.0f); WF32(PL(1) + 16, BF32(o + 0x34) - 2.0f);
    if (r >= 0.0f) WF32(0x8012E70Cu + BU32(o + 4) * 68u, r);
    cpu_set_reg(c, 18, rec);
}
static void s_ring_mid(MipsCpu *c) { ring(c, 12.0f); }
static void s_ring_far(MipsCpu *c) { ring(c, 30.0f); }
static void s_ring_hit_already(MipsCpu *c) { ring(c, 5.0f); WU8(BU32(0x8039A530u) + 5, 0xFF); }
static void s_ring_busy(MipsCpu *c) { ring(c, 5.0f); WU16(0x8014A250u + 0x808u + 0x6C4, 3); }
static void s_ring_inactive(MipsCpu *c) { ring(c, 5.0f); WU8(PL(1) + 0x308, 0); }
static void s_ring_nobody(MipsCpu *c) { ring(c, 5.0f); WU16(0x801543CAu, 0); }
static CandRet ad_91490x(MipsCpu *c) { (void)c; b_80391490_counter_inc(); return (CandRet){ 0, 0 }; }
static CandRet ad_914A8x(MipsCpu *c) { (void)c; b_803914A8_counter_clear(); return (CandRet){ 0, 0 }; }
static CandRet ad_90D38x(MipsCpu *c) { (void)c; b_80390D38_health_respawn(); return (CandRet){ 0, 0 }; }
static CandRet ad_90B10x(MipsCpu *c) { (void)c; b_80390B10_shield_respawn(); return (CandRet){ 0, 0 }; }
/* state 0 kept while the weapon is something else (state != weapon only on
 * change; a state of 0 with weapon 0 natural in fl_k0_007) */
static void s_none(MipsCpu *c) { (void)c; }

#define BS  "battle_start.bin.gz"
#define BK1 "battle_k1.bin.gz"
#define BK2 "battle_k2.bin.gz"
#define BK3 "battle_k3.bin.gz"
#define BK7 "battle_k7.bin.gz"
#define F0  "fl_k0_007.bin.gz"
#define F2  "fl_k2_005.bin.gz"
#define F4  "fl_k4_007.bin.gz"
#define CAP 0x800B0180u   /* frame dispatcher: 0x800B047C calls +0x14(rec, 1) */
#define CAPT 0x800B1F44u  /* teardown: 0x800B1FB0 calls +0x14(rec, 0) */

const Case g_cases3[] = {
    /* natural, direct */
    { "AA8C_nat_k2_p0",      BK2, 0x8038AA8C, 0, 0, s_p0, ad_AA8C, RET_NONE, 0 },
    { "AA8C_nat_k2_p1",      BK2, 0x8038AA8C, 0, 0, s_p1, ad_AA8C, RET_NONE, 0 },
    { "AA8C_nat_k7_p0",      BK7, 0x8038AA8C, 0, 0, s_p0, ad_AA8C, RET_NONE, 0 },
    { "AA8C_nat_f0_p0",      F0,  0x8038AA8C, 0, 0, s_p0, ad_AA8C, RET_NONE, 1 },
    { "AA8C_nat_f4_p0",      F4,  0x8038AA8C, 0, 0, s_p0, ad_AA8C, RET_NONE, 0 },
    /* captured from the game's dispatcher 0x800B0868 */
    { "AA8C_cap_k2_1",       BK2, 0x8038AA8C, CAP, 1, s_none, ad_AA8C, RET_NONE, 0 },
    { "AA8C_cap_k2_teardown",BK2, 0x8038AA8C, CAPT, 1, s_none, ad_AA8C, RET_NONE, 0 },
    { "AA8C_cap_f0_teardown",F0,  0x8038AA8C, CAPT, 1, s_none, ad_AA8C, RET_NONE, 0 },
    { "AA8C_cap_f0_1",       F0,  0x8038AA8C, CAP, 1, s_none, ad_AA8C, RET_NONE, 0 },
    { "AA8C_cap_f2_1",       F2,  0x8038AA8C, CAP, 1, s_none, ad_AA8C, RET_NONE, 0 },
    { "AA8C_cap_bs_1",       BS,  0x8038AA8C, CAP, 1, s_none, ad_AA8C, RET_NONE, 0 },
    /* release */
    { "AA8C_rel_state0",     BK2, 0x8038AA8C, 0, 0, s_rel0, ad_AA8C, RET_NONE, 1 },
    { "AA8C_rel_state1",     BK3, 0x8038AA8C, 0, 0, s_rel1, ad_AA8C, RET_NONE, 1 },
    { "AA8C_rel_state2",     BK2, 0x8038AA8C, 0, 0, s_rel2, ad_AA8C, RET_NONE, 1 },
    { "AA8C_rel_dead",       BS,  0x8038AA8C, 0, 0, s_dead, ad_AA8C, RET_NONE, 1 },
    { "AA8C_rel_hiword",     BK7, 0x8038AA8C, 0, 0, s_hi, ad_AA8C, RET_NONE, 1 },
    /* colour, visibility */
    { "AA8C_alpha_lo",       BK2, 0x8038AA8C, 0, 0, s_alpha_lo, ad_AA8C, RET_NONE, 0 },
    { "AA8C_alpha_hi",       BK3, 0x8038AA8C, 0, 0, s_alpha_hi, ad_AA8C, RET_NONE, 0 },
    { "AA8C_view0",          BK2, 0x8038AA8C, 0, 0, s_view0, ad_AA8C, RET_NONE, 0 },
    { "AA8C_view1_w8",       BK2, 0x8038AA8C, 0, 0, s_view1, ad_AA8C, RET_NONE, 0 },
    { "AA8C_view_neg",       BK3, 0x8038AA8C, 0, 0, s_viewneg, ad_AA8C, RET_NONE, 0 },
    { "AA8C_view3",          BK7, 0x8038AA8C, 0, 0, s_view3, ad_AA8C, RET_NONE, 0 },
    /* weapon changes */
    { "AA8C_chg_w0",         BK2, 0x8038AA8C, 0, 0, s_c0, ad_AA8C, RET_NONE, 1 },
    { "AA8C_chg_w0_view",    BS,  0x8038AA8C, 0, 0, s_c0v, ad_AA8C, RET_NONE, 1 },
    { "AA8C_chg_w1",         BK3, 0x8038AA8C, 0, 0, s_c1, ad_AA8C, RET_NONE, 1 },
    { "AA8C_chg_w1_view",    BK2, 0x8038AA8C, 0, 0, s_c1v, ad_AA8C, RET_NONE, 1 },
    { "AA8C_chg_w2",         BS,  0x8038AA8C, 0, 0, s_c2, ad_AA8C, RET_NONE, 1 },
    { "AA8C_chg_w3",         BK2, 0x8038AA8C, 0, 0, s_c3, ad_AA8C, RET_NONE, 1 },
    { "AA8C_chg_w4_rel0",    BK3, 0x8038AA8C, 0, 0, s_c4, ad_AA8C, RET_NONE, 1 },
    { "AA8C_chg_w5_rel1",    BK7, 0x8038AA8C, 0, 0, s_c5, ad_AA8C, RET_NONE, 1 },
    { "AA8C_chg_w6",         BK1, 0x8038AA8C, 0, 0, s_c6, ad_AA8C, RET_NONE, 1 },
    { "AA8C_chg_w7",         BS,  0x8038AA8C, 0, 0, s_c7, ad_AA8C, RET_NONE, 1 },
    { "AA8C_chg_w8",         BK3, 0x8038AA8C, 0, 0, s_c8, ad_AA8C, RET_NONE, 1 },
    { "AA8C_chg_w9_carry",   BK2, 0x8038AA8C, 0, 0, s_c9, ad_AA8C, RET_NONE, 1 },
    { "AA8C_chg_w0_p1",      BK2, 0x8038AA8C, 0, 0, s_c0_p1, ad_AA8C, RET_NONE, 1 },
    { "AA8C_chg_w1_p1",      BK7, 0x8038AA8C, 0, 0, s_c1_p1, ad_AA8C, RET_NONE, 1 },
    /* steady state 1 */
    { "AA8C_s1",             BK2, 0x8038AA8C, 0, 0, s_s1, ad_AA8C, RET_NONE, 1 },
    { "AA8C_s1_fire",        BK3, 0x8038AA8C, 0, 0, s_s1_fire, ad_AA8C, RET_NONE, 1 },
    { "AA8C_s1_fire_view",   BS,  0x8038AA8C, 0, 0, s_s1_fire_v, ad_AA8C, RET_NONE, 1 },
    { "AA8C_s1_flash",       BK7, 0x8038AA8C, 0, 0, s_s1_flash, ad_AA8C, RET_NONE, 1 },
    { "AA8C_s1_wrap",        BK7, 0x8038AA8C, 0, 0, s_s1_wrap, ad_AA8C, RET_NONE, 1 },
    { "AA8C_s1_fire_noview", BK2, 0x8038AA8C, 0, 0, s_s1_fire_noview, ad_AA8C, RET_NONE, 1 },
    { "AA8C_s0_fire_noview", BS,  0x8038AA8C, 0, 0, s_s0_fire_noview, ad_AA8C, RET_NONE, 1 },
    { "AA8C_s1_expire",      BK2, 0x8038AA8C, 0, 0, s_s1_expire, ad_AA8C, RET_NONE, 1 },
    { "AA8C_s1_expire_fire", BK3, 0x8038AA8C, 0, 0, s_s1_expire_fire, ad_AA8C, RET_NONE, 1 },
    /* steady state 0 */
    { "AA8C_s0",             BK2, 0x8038AA8C, 0, 0, s_s0, ad_AA8C, RET_NONE, 1 },
    { "AA8C_s0_idle",        BK3, 0x8038AA8C, 0, 0, s_s0_idle, ad_AA8C, RET_NONE, 1 },
    { "AA8C_s0_step",        BS,  0x8038AA8C, 0, 0, s_s0_step, ad_AA8C, RET_NONE, 1 },
    { "AA8C_s0_wrap",        BK7, 0x8038AA8C, 0, 0, s_s0_wrap, ad_AA8C, RET_NONE, 1 },
    { "AA8C_s0_end",         BK2, 0x8038AA8C, 0, 0, s_s0_end, ad_AA8C, RET_NONE, 1 },
    { "AA8C_s0_wait",        BK3, 0x8038AA8C, 0, 0, s_s0_wait, ad_AA8C, RET_NONE, 1 },
    { "AA8C_s0_flash",       BS,  0x8038AA8C, 0, 0, s_s0_flash, ad_AA8C, RET_NONE, 1 },
    { "AA8C_s0_flash_end",   BK7, 0x8038AA8C, 0, 0, s_s0_flash_end, ad_AA8C, RET_NONE, 1 },
    { "AA8C_s0_fire",        BK2, 0x8038AA8C, 0, 0, s_s0_fire, ad_AA8C, RET_NONE, 1 },
    { "AA8C_s0_fire_view",   BK3, 0x8038AA8C, 0, 0, s_s0_fire_v, ad_AA8C, RET_NONE, 1 },
    { "AA8C_s0_fire_view_p1",BS,  0x8038AA8C, 0, 0, s_s0_fire_v1, ad_AA8C, RET_NONE, 1 },
    { "AA8C_s0_second",      BK7, 0x8038AA8C, 0, 0, s_s0_two, ad_AA8C, RET_NONE, 1 },
    { "AA8C_p1_s1_fire",     BK2, 0x8038AA8C, 0, 0, s_p1_s1_fire, ad_AA8C, RET_NONE, 1 },
    { "AA8C_p1_s1_expire",   BK3, 0x8038AA8C, 0, 0, s_p1_s1_expire, ad_AA8C, RET_NONE, 1 },
    { "AA8C_p1_s1_flash",    BS,  0x8038AA8C, 0, 0, s_p1_s1_flash, ad_AA8C, RET_NONE, 1 },
    { "AA8C_p1_s0_step",     BK7, 0x8038AA8C, 0, 0, s_p1_s0_step, ad_AA8C, RET_NONE, 1 },
    { "AA8C_p1_s0_wrap",     BK2, 0x8038AA8C, 0, 0, s_p1_s0_wrap, ad_AA8C, RET_NONE, 1 },
    { "AA8C_p1_s0_end",      BK3, 0x8038AA8C, 0, 0, s_p1_s0_end, ad_AA8C, RET_NONE, 1 },
    { "AA8C_p1_s0_flash",    BS,  0x8038AA8C, 0, 0, s_p1_s0_flash, ad_AA8C, RET_NONE, 1 },
    { "AA8C_p1_s0_flash_end",BK7, 0x8038AA8C, 0, 0, s_p1_s0_flash_end, ad_AA8C, RET_NONE, 1 },
    { "AA8C_p1_rel_state0",  BK2, 0x8038AA8C, 0, 0, s_p1_rel0, ad_AA8C, RET_NONE, 1 },
    { "AA8C_p1_rel_state1",  BK3, 0x8038AA8C, 0, 0, s_p1_rel1, ad_AA8C, RET_NONE, 1 },
    { "AA8C_p1_chg_w4_rel0", BS,  0x8038AA8C, 0, 0, s_p1_c4, ad_AA8C, RET_NONE, 1 },
    { "AA8C_p1_chg_w5_rel1", BK7, 0x8038AA8C, 0, 0, s_p1_c5, ad_AA8C, RET_NONE, 1 },
    { "AA8C_p1_alpha",       BK2, 0x8038AA8C, 0, 0, s_p1_alpha, ad_AA8C, RET_NONE, 1 },
    { "AA8C_p1_chg_w2",      BK3, 0x8038AA8C, 0, 0, s_p1_c2, ad_AA8C, RET_NONE, 1 },
    { "RULE_7E30_kill",      BK2, 0x800F7E30, 0, 0, s_7e30_kill, ad_7E30, RET_NONE, 1 },
    { "RULE_7E30_neg",       BK3, 0x800F7E30, 0, 0, s_7e30_neg, ad_7E30, RET_NONE, 1 },
    { "RULE_7E30_wrap",      BS,  0x800F7E30, 0, 0, s_7e30_wrap, ad_7E30, RET_NONE, 1 },
    { "RULE_7E30_hibits",    BK7, 0x800F7E30, 0, 0, s_7e30_hibits, ad_7E30, RET_NONE, 1 },
    { "RULE_7E70_reset",     BK2, 0x800F7E70, 0, 0, s_7e70, ad_7E70, RET_NONE, 16 },
    { "RULE_7E70_nat",       "battle/hit_k0/h_006.bin.gz", 0x800F7E70, 0, 0, s_none, ad_7E70, RET_NONE, 0 },
    { "RULE_C55E4_battle",   BK2, 0x800C55E4, 0, 0, s_c55_battle, ad_C55E4, RET_NONE, 1 },
    { "RULE_C55E4_mode4",    BK3, 0x800C55E4, 0, 0, s_c55_mode4, ad_C55E4, RET_NONE, 1 },
    { "RULE_C55E4_race",     BS,  0x800C55E4, 0, 0, s_c55_race, ad_C55E4, RET_NONE, 0 },
    { "RULE_C55E4_mode5",    BK7, 0x800C55E4, 0, 0, s_c55_mode5, ad_C55E4, RET_NONE, 0 },
    { "RULE_C55E4_negc",     BK2, 0x800C55E4, 0, 0, s_c55_neg, ad_C55E4, RET_NONE, 1 },
    { "E088_kind9",          BK2, 0x8038E088, 0, 0, s_e088_k9, ad_E088x, RET_NONE, 0 },
    { "E088_kindFF",         BK3, 0x8038E088, 0, 0, s_e088_kFF, ad_E088x, RET_NONE, 0 },
    { "E088_kind0",          BK7, 0x8038E088, 0, 0, s_e088_k0, ad_E088x, RET_NONE, 0 },
    { "E088_kind1",          BK2, 0x8038E088, 0, 0, s_e088_k1, ad_E088x, RET_NONE, 0 },
    { "E088_kind4",          BK3, 0x8038E088, 0, 0, s_e088_k4, ad_E088x, RET_NONE, 0 },
    { "E088_kind6",          BK7, 0x8038E088, 0, 0, s_e088_k6, ad_E088x, RET_NONE, 0 },
    { "E088_kind8",          BK2, 0x8038E088, 0, 0, s_e088_k8, ad_E088x, RET_NONE, 0 },
    { "914B4_neg_flag_pos",  BK2, 0x803914B4, 0, 0, s_hit_neg_flag_pos, ad_914B4x, RET_NONE, 1 },
    { "914B4_neg_flag_zero", BK3, 0x803914B4, 0, 0, s_hit_neg_flag_zero, ad_914B4x, RET_NONE, 1 },
    { "914B4_neg_flag_neg",  BS,  0x803914B4, 0, 0, s_hit_neg_flag_neg, ad_914B4x, RET_NONE, 1 },
    { "914B4_neg_noflag",    BK7, 0x803914B4, 0, 0, s_hit_neg_noflag, ad_914B4x, RET_NONE, 1 },
    { "914B4_wrap",          BK2, 0x803914B4, 0, 0, s_hit_wrap, ad_914B4x, RET_NONE, 1 },
    { "914B4_hibits_view3",  BK3, 0x803914B4, 0, 0, s_hit_4view, ad_914B4x, RET_NONE, 1 },
    { "90D38_wait_still",    BK2, 0x80390D38, 0, 0, s_d38_wait, ad_90D38x, RET_NONE, 0 },
    { "90D38_taken_rotate",  BK3, 0x80390D38, 0, 0, s_d38_rot, ad_90D38x, RET_NONE, 1 },
    { "90D38_probe_wrap",    BS,  0x80390D38, 0, 0, s_d38_wrap, ad_90D38x, RET_NONE, 1 },
    { "90D38_probe_walk",    BK2, 0x80390D38, 0, 0, s_d38_walk, ad_90D38x, RET_NONE, 1 },
    { "90D38_taken_empty",   BK3, 0x80390D38, 0, 0, s_d38_empty, ad_90D38x, RET_NONE, 1 },
    { "90B10_probe_walk",    BS,  0x80390B10, 0, 0, s_b10_walk, ad_90B10x, RET_NONE, 1 },
    { "90B10_taken_empty",   BK7, 0x80390B10, 0, 0, s_b10_empty, ad_90B10x, RET_NONE, 1 },
    { "90F60_wait_still",    BK2, 0x80390F60, 0, 0, s_f60_wait, ad_90F60x, RET_NONE, 0 },
    { "90F60_taken_rotate",  BK3, 0x80390F60, 0, 0, s_f60_rot, ad_90F60x, RET_NONE, 1 },
    { "90F60_probe_wrap",    BS,  0x80390F60, 0, 0, s_f60_wrap, ad_90F60x, RET_NONE, 1 },
    { "90F60_probe_walk",    BK7, 0x80390F60, 0, 0, s_f60_walk, ad_90F60x, RET_NONE, 1 },
    { "90F60_taken_empty",   BK2, 0x80390F60, 0, 0, s_f60_empty, ad_90F60x, RET_NONE, 1 },
    { "90F60_no_players",    BK3, 0x80390F60, 0, 0, s_f60_noplayers, ad_90F60x, RET_NONE, 1 },
    { "90F60_fadeout_clamp", BS,  0x80390F60, 0, 0, s_f60_out_clamp, ad_90F60x, RET_NONE, 1 },
    { "90F60_fadeout_done",  BK7, 0x80390F60, 0, 0, s_f60_out_done, ad_90F60x, RET_NONE, 1 },
    { "90F60_countdown",     BK2, 0x80390F60, 0, 0, s_f60_count, ad_90F60x, RET_NONE, 1 },
    { "F938_armour_fading",  BK2, 0x8038F938, 0, 0, s_f938_armfade, ad_F938x, RET_NONE, 1 },
    { "F938_armour_dead",    BK3, 0x8038F938, 0, 0, s_f938_armdead, ad_F938x, RET_NONE, 1 },
    { "F938_bubble_dead",    BS,  0x8038F938, 0, 0, s_f938_bubdead, ad_F938x, RET_NONE, 1 },
    { "F938_alpha_hi_kept",  BK7, 0x8038F938, 0, 0, s_f938_alpha_hi, ad_F938x, RET_NONE, 1 },
    { "F938_shrink_more",    BK2, 0x8038F938, 0, 0, s_f938_shrink_more, ad_F938x, RET_NONE, 1 },
    { "F938_grow_step",      BK3, 0x8038F938, 0, 0, s_f938_grow_step, ad_F938x, RET_NONE, 1 },
    { "F938_inactive",       BS,  0x8038F938, 0, 0, s_f938_none, ad_F938x, RET_NONE, 0 },
    { "925D0_gm4_1view",     BK2, 0x803925D0, 0, 0, s_hs_4_1, ad_925D0x, RET_NONE, 1 },
    { "925D0_gm4_2view",     BK3, 0x803925D0, 0, 0, s_hs_4_2, ad_925D0x, RET_NONE, 1 },
    { "925D0_gm4_3view",     BS,  0x803925D0, 0, 0, s_hs_4_3, ad_925D0x, RET_NONE, 1 },
    { "925D0_gm4_noplayer",  BK7, 0x803925D0, 0, 0, s_hs_4_4_0, ad_925D0x, RET_NONE, 1 },
    { "925D0_gm7",           BK2, 0x803925D0, 0, 0, s_hs_7, ad_925D0x, RET_NONE, 1 },
    { "D798_target_dead",    BK2, 0x8038D798, 0, 0, s_d798_dead, ad_D798x, RET_NONE, 0 },
    { "D798_target_inactive",BK3, 0x8038D798, 0, 0, s_d798_inactive, ad_D798x, RET_NONE, 0 },
    { "D798_target_excluded",BS,  0x8038D798, 0, 0, s_d798_excluded, ad_D798x, RET_NONE, 0 },
    { "D798_zero_radius",    BK7, 0x8038D798, 0, 0, s_d798_tiny, ad_D798x, RET_NONE, 0 },
    { "D798_no_players",     BK2, 0x8038D798, 0, 0, s_d798_nobody, ad_D798x, RET_NONE, 0 },
    { "D798_one_player",     BK3, 0x8038D798, 0, 0, s_d798_one, ad_D798x, RET_NONE, 1 },
    { "D798_edge", BK2, 0x8038D798, 0, 0, s_d798_edge, ad_D798x, RET_NONE, 0 },
    { "D798_edge1", BK2, 0x8038D798, 0, 0, s_d798_edge1, ad_D798x, RET_NONE, 0 },
    { "D798_mid", BK3, 0x8038D798, 0, 0, s_d798_mid, ad_D798x, RET_NONE, 0 },
    { "D798_shfwd", BK2, 0x8038D798, 0, 0, s_d798_shfwd, ad_D798x, RET_NONE, 0 },
    { "D798_shback", BK3, 0x8038D798, 0, 0, s_d798_shback, ad_D798x, RET_NONE, 0 },
    { "D798_shside", BS, 0x8038D798, 0, 0, s_d798_shside, ad_D798x, RET_NONE, 0 },
    { "D798_none0", BK2, 0x8038D798, 0, 0, s_d798_none0, ad_D798x, RET_NONE, 0 },
    { "D798_p0", BK3, 0x8038D798, 0, 0, s_d798_p0, ad_D798x, RET_NONE, 0 },
    { "D798_edge_lh", BK2, 0x8038D798, 0, 0, s_d798_edge_lh, ad_D798x, RET_NONE, 0 },
    { "D798_k20", BK2, 0x8038D798, 0, 0, s_d798_k20, ad_D798x, RET_NONE, 0 },
    { "D798_kbig", BK2, 0x8038D798, 0, 0, s_d798_kbig, ad_D798x, RET_NONE, 0 },
    { "D798_cnt1", BK2, 0x8038D798, 0, 0, s_d798_cnt1, ad_D798x, RET_NONE, 0 },
    { "D798_ain", BK2, 0x8038D798, 0, 0, s_d798_ain, ad_D798x, RET_NONE, 0 },
    { "D798_aout", BK2, 0x8038D798, 0, 0, s_d798_aout, ad_D798x, RET_NONE, 0 },
    { "D798_aneg", BK2, 0x8038D798, 0, 0, s_d798_aneg, ad_D798x, RET_NONE, 0 },
    { "D498_tier_mid",       BK7, 0x8038D498, 0, 0, s_ring_mid, ad_D498x, RET_NONE, 1 },
    { "D498_tier_far",       BK7, 0x8038D498, 0, 0, s_ring_far, ad_D498x, RET_NONE, 1 },
    { "D498_already_hit",    BK7, 0x8038D498, 0, 0, s_ring_hit_already, ad_D498x, RET_NONE, 0 },
    { "D498_car_busy",       BK7, 0x8038D498, 0, 0, s_ring_busy, ad_D498x, RET_NONE, 0 },
    { "D498_inactive",       BK7, 0x8038D498, 0, 0, s_ring_inactive, ad_D498x, RET_NONE, 0 },
    { "D498_no_players",     BK7, 0x8038D498, 0, 0, s_ring_nobody, ad_D498x, RET_NONE, 0 },
    { "D498_trace_rec",      "battle/hit_k0/h_004.bin.gz", 0x8038D498, 0, 0, s_ring_mid, ad_D498x, RET_NONE, 1 },
    { "91490_k3",            BK3, 0x80391490, 0, 0, s_none, ad_91490x, RET_NONE, 1 },
    { "91490_trace",         "battle/hit_k0/h_005.bin.gz", 0x80391490, 0, 0, s_none, ad_91490x, RET_NONE, 1 },
    { "914A8_k7",            BK7, 0x803914A8, 0, 0, s_c55_battle, ad_914A8x, RET_NONE, 0 },
    { "914A8_trace",         "battle/hit_k0/h_005.bin.gz", 0x803914A8, 0, 0, s_none, ad_914A8x, RET_NONE, 0 },
    { "90D38_running",       BK7, 0x80390D38, 0, 0, s_d38_run, ad_90D38x, RET_NONE, 1 },
    { "90B10_wait_still",    BK3, 0x80390B10, 0, 0, s_b10_wait, ad_90B10x, RET_NONE, 0 },
    { "90B10_taken_rotate",  BK2, 0x80390B10, 0, 0, s_b10_rot, ad_90B10x, RET_NONE, 1 },
    { "90B10_probe_wrap",    BK7, 0x80390B10, 0, 0, s_b10_wrap, ad_90B10x, RET_NONE, 1 },
    { "90B10_running",       BS,  0x80390B10, 0, 0, s_b10_run, ad_90B10x, RET_NONE, 1 },
    { 0 }
};
