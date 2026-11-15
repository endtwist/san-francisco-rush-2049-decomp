/* cases4.c — batch 15 lane G: designed boundary states that kill the
 * surviving mutants of five V2 battle rows (docs/068 sec. 8):
 * 0x8010C7F4 contact mine, 0x8038A95C HUD release, 0x8038AA14 lock-on release,
 * 0x8038D498 sonic ring, 0x803908D0 battle init.
 * Rules as cases.c: real captures; every "edit:" is applied identically to
 * REF (ROM in the oracle) and CAND (decompiled C) before the call, and a case
 * is kept only when the two sides are byte-identical. */
#include "cases.h"
#include "../src/battle.h"
#include "../src/bx_mem.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

#define PL(i) (0x80152818u + 0x3B8u * (uint32_t)(i))
#define HUD(i) (0x80399550u + 328u * (uint32_t)(i))
#define LOCK(i) (0x80399120u + 268u * (uint32_t)(i))
#define BS "battle_start.bin.gz"
#define BK2 "battle_k2.bin.gz"
#define BK3 "battle_k3.bin.gz"
#define BK7 "battle_k7.bin.gz"
#define FK0 "fl_k0_007.bin.gz"


/* ===================== 0x8038A95C HUD handle release ====================
 * fl_k0_007 is the one capture where P0's HUD holds five live handles AND a
 * live +0x104 handle, so the +0x104 arm (release, slot := -1, byte +0x139 :=
 * 0xFF) runs. The bytes the off-by-one / negated-offset stores would hit
 * (+0x103, +0x108, +0x138, +0x13A, hud-0x104, hud-0x139) are not 0xFF there. */
static CandRet ad_A95C(MipsCpu *c) { b_8038A95C_hud_release((s32)R32(c, 20)); return (CandRet){ 0, 0 }; }
static void s_a95c_live_p0(MipsCpu *c) { cpu_set_reg(c, 20, 0); }
/* edit: P0's six live handles moved to P1's HUD (P0's become -1), so the
 * +0x104 arm runs for player 1 (hud-0x104 / hud-0x139 then lie in P0's HUD
 * block, holding 0x3EEF012D / 0x5B in this capture). */
static void s_a95c_live_p1(MipsCpu *c)
{
    for (uint32_t k = 0; k < 5; k++) { WU32(HUD(1) + 4u * k, BU32(HUD(0) + 4u * k)); WU32(HUD(0) + 4u * k, 0xFFFFFFFFu); }
    WU32(HUD(1) + 0x104, BU32(HUD(0) + 0x104)); WU32(HUD(0) + 0x104, 0xFFFFFFFFu);
    WU8(HUD(1) + 0x139, 0x04);
    cpu_set_reg(c, 20, 1);
}

/* ===================== 0x8038AA14 lock-on handle release ================
 * edit: live handles in player 1's lock-on slots 0 and 4 only (first / last
 * loop index; player 1 so that p*268 and p/268 address different blocks). */
static CandRet ad_AA14(MipsCpu *c) { b_8038AA14_lock_release((s32)R32(c, 4)); return (CandRet){ 0, 0 }; }
static void s_aa14_ends_fk0(MipsCpu *c)
{   /* two of P0's live HUD handles (0x44, 0x5C in this capture) */
    WU32(LOCK(1) + 0, BU32(HUD(0) + 0)); WU32(LOCK(1) + 16, BU32(HUD(0) + 16));
    cpu_set_args(c, 1, 0, 0, 0);
}
static void s_aa14_ends_k3(MipsCpu *c)
{   /* P1's HUD slot words (handle 0 in this capture) */
    WU32(LOCK(1) + 0, BU32(HUD(1) + 0)); WU32(LOCK(1) + 16, BU32(HUD(1) + 4));
    cpu_set_args(c, 1, 0, 0, 0);
}

/* ===================== 0x8010C7F4 contact mine ==========================
 * The shield decision is the sign of out.z = rel . row2(P1 frame), rel =
 * blast - P1 position. edit: P1's frame row 2 (+0x44..+0x4C) set to one unit
 * axis, P1 position and the blast point set to exact binary values, so the
 * true out.z is exactly 0 (front: tests `0 <= z`) or a small negative
 * (back) for which every wrong operand (negated offset, + for -, an operand
 * one byte off, a dropped component store, the frame read from pl-0x2C)
 * gives z >= 0. The C's 12-byte scratch at 0x80800000 is zero (outside RDRAM,
 * not compared), so a store one byte off leaves a zero byte in the float.
 * Owner poison: the bytes beside the owner byte (+0x64, +0x66) and obj-0x65
 * hold 1 (= the victim), so reading the owner from a wrong offset makes
 * source == victim and the damage call does nothing. Object flag byte +4
 * gets bit 0 so a wrong mask (0xFFFC) is visible. */
static CandRet ad_C7F4(MipsCpu *c) { b_8010C7F4_mine_trigger(R32(c, 4)); return (CandRet){ 0, 0 }; }
static void mine2(MipsCpu *c, int shield, const float row[3], const float pos[3], const uint32_t blast[3])
{
    uint32_t o = 0x8014D280u, t = PL(1);
    WU8(o + 0x5C, 1); WU8(o + 0x65, 0);
    WU8(o + 0x64, 1); WU8(o + 0x66, 1); WU8(o - 0x65, 1);
    WU8(o + 4, BU8(o + 4) | 1u);
    for (uint32_t k = 0; k < 3; k++) {
        WF32(t + 0x44 + 4u * k, row[k]);
        WF32(t + 8 + 4u * k, pos[k]);
        WU32(o + 0x44 + 4u * k, blast[k]);
    }
    if (shield) WU8(t + 0x384, 5);
    cpu_set_args(c, o, 0, 0, 0);
}
/* x: px = 512 (0x44000000: px read one byte later is a denormal, one byte
 * earlier starts with 0x9A, negative), blast x = 511 -> z = -1; mutants:
 * 511 + 512, 511 - F(pl+0) (a denormal), [0,b0,b1,b2] of -1.0 = denormal,
 * dropped store = 0, frame from pl-0x2C = 0: all >= 0. */
static void s_c7f4_x(MipsCpu *c)
{
    const float row[3] = { 1, 0, 0 }, pos[3] = { 512.0f, 0.5f, 0.125f };
    const uint32_t b[3] = { 0x43FF8000u /* 511 */, 0x3F000000u, 0x3E000000u };
    mine2(c, 1, row, pos, b);
}
/* y: py = 0.5, blast y = 0.25 -> z = -0.25 (0xBE800000); mutants: F(obj-0x48)
 * (= 0.94 in the capture) - 0.5, 0.25 - F(pl-4) (= 0), 0.25 + 0.5, a store
 * one byte early leaves [80,00,00,00] = -0.0 (front), one byte late a
 * denormal, dropped store 0. */
static void s_c7f4_y(MipsCpu *c)
{
    const float row[3] = { 0, 1, 0 }, pos[3] = { 512.0f, 0.5f, 0.125f };
    const uint32_t b[3] = { 0x44000000u, 0x3E800000u /* 0.25 */, 0x3E000000u };
    mine2(c, 1, row, pos, b);
}
/* z: pz = 0.125, blast z = 0.0625 -> z = -0.0625 (0xBD800000); blast y word
 * 0x3F800040 so blast z read one byte early = 0x403D8000 (2.96, front);
 * F(obj-0x4C) = 0.15 in the capture, > 0.125. */
static void s_c7f4_z(MipsCpu *c)
{
    const float row[3] = { 0, 0, 1 }, pos[3] = { 512.0f, 0.5f, 0.125f };
    const uint32_t b[3] = { 0x44000000u, 0x3F800040u, 0x3D800000u /* 0.0625 */ };
    mine2(c, 1, row, pos, b);
}
/* edge: blast == P1 position exactly -> z == 0 -> front (280), `<` -> 800 */
static void s_c7f4_edge(MipsCpu *c)
{
    const float row[3] = { 1, 0, 0 }, pos[3] = { 512.0f, 0.5f, 0.125f };
    const uint32_t b[3] = { 0x44000000u, 0x3F000000u, 0x3E000000u };
    mine2(c, 1, row, pos, b);
}
/* no shield (the third damage call) with the owner poison */
static void s_c7f4_plain(MipsCpu *c)
{
    const float row[3] = { 1, 0, 0 }, pos[3] = { 512.0f, 0.5f, 0.125f };
    const uint32_t b[3] = { 0x44000000u, 0x3F000000u, 0x3E000000u };
    mine2(c, 0, row, pos, b);
}

/* ===================== 0x8038D498 sonic ring ============================
 * battle_k7 holds one live kind-7 ring record (BU32 0x8039A530, owner P0,
 * hit mask +5 = 0). edit (ring_exact): ring centre (obj +0x2C) = (-540, -14,
 * 230), radius table entry = 0.75 (R = 3, R*R = 9, tier 1.0 / 800 damage),
 * the target at centre + 3 * axis, so d2 == R*R exactly (tests `<=`), d == 3
 * and the unit direction is exactly an axis. The target's frame is the
 * identity, its health 2000 (800 vs 801 damage both visible), and its car's
 * two impulse vectors (+0x124.. / +0x13C..) hold 1, 2, 4 / 8, 16, 32, so a
 * read one byte off or a negated operand is visible after adding the impulse
 * (330000 / 66000: one-ulp changes of these constants are exact at |dir| 1 / 0).
 */
static CandRet ad_D498(MipsCpu *c) { b_8038D498_sonic_ring(R32(c, 18)); return (CandRet){ 0, 0 }; }
static const float RING_C[3] = { -540.0f, -14.0f, 230.0f };
static uint32_t ring_exact(MipsCpu *c, int who, int axis)
{
    uint32_t rec = BU32(0x8039A530u), o = BU32(rec + 0x60), t = PL(who), car = 0x8014A250u + 0x808u * (uint32_t)who;
    static const float vel[6] = { 1, 2, 4, 8, 16, 32 };
    for (uint32_t k = 0; k < 3; k++) {
        WF32(o + 0x2C + 4u * k, RING_C[k]);
        WF32(t + 8 + 4u * k, RING_C[k] + (k == (uint32_t)axis ? 3.0f : 0.0f));
    }
    WF32(0x8012E70Cu + BU32(o + 4) * 68u, 0.75f);
    for (uint32_t k = 0; k < 9; k++) WF32(t + 0x2C + 4u * k, (k % 4 == 0) ? 1.0f : 0.0f);
    WU16(t + 0x386, 2000); WU32(t + 0x38C, 0);
    for (uint32_t k = 0; k < 3; k++) { WF32(car + 0x124 + 4u * k, vel[k]); WF32(car + 0x13C + 4u * k, vel[3 + k]); }
    cpu_set_reg(c, 18, rec);
    return rec;
}
/* x axis: dir (1,0,0): v = (330000, 66000, 0). Also: byte P0+0x5D (read as
 * the car index by a `t - PL_CAR` operand for P1) := 0 = the owner's car.
 * (No poison in the C-only scratch above RDRAM: the ROM keeps that buffer in
 * its frame, so a word written only on the C side is not a shared state.) */
static void s_ring_x(MipsCpu *c) { ring_exact(c, 1, 0); WU8(PL(0) + 0x5D, 0); }
/* y axis: dir (0,1,0): v.y = 330000 + 66000 (one ulp of 330000 is exact here) */
static void s_ring_y(MipsCpu *c) { ring_exact(c, 1, 1); }
/* z axis, and the car's +0x140 = -0.0: the store 0 + -0 = +0 differs from a
 * dropped store */
static void s_ring_z_neg0(MipsCpu *c) { ring_exact(c, 1, 2); WU32(0x8014A250u + 0x808u + 0x140, 0x80000000u); }
/* hit mask +5 = 4 (bit 2 << car 1, not 1 << car 1): P1 is still hit */
static void s_ring_mask4(MipsCpu *c) { uint32_t r = ring_exact(c, 1, 0); WU8(r + 5, 4); }
/* bytes beside the owner byte +4 (+3, +5 = mask with bit 0 = the owner's car
 * only, and rec-4) := 1 = the target: reading the owner from a wrong offset
 * makes source == target (no damage) or skips the target */
static void s_ring_owner_poison(MipsCpu *c) { uint32_t r = ring_exact(c, 1, 0); WU8(r + 3, 1); WU8(r + 5, 1); WU8(r - 4, 1); }
/* player count 0 / 1 with the owner moved to P1 and P0 in range (count 0:
 * nothing; count 1: P0 hit), and count 1 with P1 in range (not processed) */
static void s_ring_cnt0_p0(MipsCpu *c) { uint32_t r = ring_exact(c, 0, 0); WU8(r + 4, 1); WU16(0x801543CAu, 0); }
static void s_ring_cnt1_p0(MipsCpu *c) { uint32_t r = ring_exact(c, 0, 0); WU8(r + 4, 1); WU16(0x801543CAu, 1); }
static void s_ring_cnt1_p1(MipsCpu *c) { ring_exact(c, 1, 0); WU16(0x801543CAu, 1); }

/* ===================== 0x803908D0 battle module init ====================
 * D_80140BDC is the number of resource banks (46 in the battle captures),
 * not a language: both lookups (0x80092E2C name, first, last, complain;
 * 0x800B24EC name, out, lo, hi, err) scan banks first..last with last
 * clamped to BDC-1 when last >= BDC. All 27 names live in bank 34 (handles
 * 0x88xx). edit (bdc35): BDC = 35, so bank 34 is the LAST bank: a last of
 * BDC-2 finds nothing (-1 / 0). edit (bank0): bank 34's entries (record table
 * 0x801161F4 + 8i, name table 0x80151AE8 + 8i, bank state 0x80156D38 + 20i
 * read by 0x80092D80) copied into bank 0, so first = 0 finds the names in
 * bank 0 and a first of 1 finds them in bank 34 (handle bits 10.. differ).
 * Outputs poisoned as s_908d0_poison in cases.c. */
static CandRet ad_908D0(MipsCpu *c) { (void)c; b_803908D0_battle_init(); return (CandRet){ 0, 0 }; }
static void poison_908d0(void)
{
    for (uint32_t a = 0x80399AF8u; a < 0x80399B60u; a += 4) WU32(a, 0x5A5A5A5Au);
    WU32(0x80394F84u, 0x5A5A5A5Au); WU32(0x80394F88u, 0x5A5A5A5Au);
}
static void s_908d0_bdc35(MipsCpu *c) { (void)c; poison_908d0(); WU8(0x80140BDCu, 35); }
/* + the next byte 0x80140BDD (0 in the captures, so a bank count read from
 * there gives last = -1, clamped like the real one) := 10: last = 9 finds
 * nothing */
static void s_908d0_bdc35_bdd(MipsCpu *c) { s_908d0_bdc35(c); WU8(0x80140BDDu, 10); }
static void s_908d0_bank0(MipsCpu *c)
{
    (void)c;
    for (uint32_t k = 0; k < 8; k++) {
        WU8(0x801161F4u + k, BU8(0x801161F4u + 8u * 34u + k));
        WU8(0x80151AE8u + k, BU8(0x80151AE8u + 8u * 34u + k));
    }
    for (uint32_t k = 0; k < 20; k++) WU8(0x80156D38u + k, BU8(0x80156D38u + 20u * 34u + k));
    poison_908d0();
}

const Case g_cases4[] = {
    { "A95C_live104_p0",     FK0, 0x8038A95C, 0, 0, s_a95c_live_p0, ad_A95C, RET_NONE, 1 },
    { "A95C_live104_p1",     FK0, 0x8038A95C, 0, 0, s_a95c_live_p1, ad_A95C, RET_NONE, 1 },
    { "AA14_ends_p1_fk0",    FK0, 0x8038AA14, 0, 0, s_aa14_ends_fk0, ad_AA14, RET_NONE, 1 },
    { "AA14_ends_p1_k3",     BK3, 0x8038AA14, 0, 0, s_aa14_ends_k3, ad_AA14, RET_NONE, 1 },
    { "C7F4_axis_x_back",    BS,  0x8010C7F4, 0, 0, s_c7f4_x, ad_C7F4, RET_NONE, 1 },
    { "C7F4_axis_y_back",    BS,  0x8010C7F4, 0, 0, s_c7f4_y, ad_C7F4, RET_NONE, 1 },
    { "C7F4_axis_z_back",    BS,  0x8010C7F4, 0, 0, s_c7f4_z, ad_C7F4, RET_NONE, 1 },
    { "C7F4_z_zero_front",   BS,  0x8010C7F4, 0, 0, s_c7f4_edge, ad_C7F4, RET_NONE, 1 },
    { "C7F4_owner_poison",   BS,  0x8010C7F4, 0, 0, s_c7f4_plain, ad_C7F4, RET_NONE, 1 },
    { "D498_exact_x",        BK7, 0x8038D498, 0, 0, s_ring_x, ad_D498, RET_NONE, 1 },
    { "D498_exact_y",        BK7, 0x8038D498, 0, 0, s_ring_y, ad_D498, RET_NONE, 1 },
    { "D498_exact_z_neg0",   BK7, 0x8038D498, 0, 0, s_ring_z_neg0, ad_D498, RET_NONE, 1 },
    { "D498_mask_bit2",      BK7, 0x8038D498, 0, 0, s_ring_mask4, ad_D498, RET_NONE, 1 },
    { "D498_owner_poison",   BK7, 0x8038D498, 0, 0, s_ring_owner_poison, ad_D498, RET_NONE, 1 },
    { "D498_count0_p0",      BK7, 0x8038D498, 0, 0, s_ring_cnt0_p0, ad_D498, RET_NONE, 0 },
    { "D498_count1_p0",      BK7, 0x8038D498, 0, 0, s_ring_cnt1_p0, ad_D498, RET_NONE, 1 },
    { "D498_count1_p1",      BK7, 0x8038D498, 0, 0, s_ring_cnt1_p1, ad_D498, RET_NONE, 0 },
    { "908D0_bdc35_k2",      BK2, 0x803908D0, 0, 0, s_908d0_bdc35, ad_908D0, RET_NONE, 1 },
    { "908D0_bdc35_start",   BS,  0x803908D0, 0, 0, s_908d0_bdc35, ad_908D0, RET_NONE, 1 },
    { "908D0_bdc35_bdd10",   BK2, 0x803908D0, 0, 0, s_908d0_bdc35_bdd, ad_908D0, RET_NONE, 1 },
    { "908D0_bank0_k2",      BK2, 0x803908D0, 0, 0, s_908d0_bank0, ad_908D0, RET_NONE, 1 },
    { "908D0_bank0_start",   BS,  0x803908D0, 0, 0, s_908d0_bank0, ad_908D0, RET_NONE, 1 },
    { 0 }
};
