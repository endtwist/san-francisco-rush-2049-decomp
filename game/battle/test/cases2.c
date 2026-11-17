/* cases2.c — differential cases for the references/battle-mode.md hand ports (image B HUD
 * pieces + main 0x8010C974). Same rules as cases.c: real dumps (fixtures/
 * or the repo dumps/ tree for names containing '/'), "edit:" setups are
 * documented state edits applied identically to REF and CAND. Adapters pass
 * `sp` = REF's frame address (r29 - frame size) for functions whose locals
 * live on the stack (see battle_hud2.c "Stack model"). */
#include "cases.h"
#include "../src/battle.h"
#include "../src/bx_mem.h"
#include <stdio.h>
#include <string.h>

#define P0 0x80152818u
#define P1 (0x80152818u + 0x3B8u)
#define PL(i) (0x80152818u + 0x3B8u * (uint32_t)(i))
static void dl_on(void) { WU32(0x80149438u, 0x807C0000u); }

/* ---------------- adapters ---------------- */
static CandRet ad_92FE4(MipsCpu *c) { return (CandRet){ (uint32_t)b_80392FE4_healthbar(R32(c, 4)), 0 }; }
static CandRet ad_91650(MipsCpu *c) { return (CandRet){ (uint32_t)b_80391650_status_icons(R32(c, 29) - 0x58), 0 }; }
static CandRet ad_91864(MipsCpu *c) { return (CandRet){ (uint32_t)b_80391864_weapon_icons(R32(c, 29) - 0x58), 0 }; }
static CandRet ad_91B00(MipsCpu *c) { b_80391B00_battle_icons(R32(c, 29) - 0x150); return (CandRet){ 0, 0 }; }

/* ---------------- 0x80392FE4 health bar ---------------- */
#define HB(i) (0x80146250u + 0x40u * (uint32_t)(i))   /* live HUD objects */
static void hb(MipsCpu *c, uint32_t obj, int p, int kind, int hp0, int hp1)
{
    dl_on();
    WU32(obj + 0x2C, (uint32_t)(p << 4 | kind));
    if (hp0 >= 0) WU16(P0 + 0x386, (uint32_t)hp0);
    if (hp1 >= 0) WU16(P1 + 0x386, (uint32_t)hp1);
    cpu_set_args(c, obj, 0, 0, 0);
}
static void s_hb_nat1(MipsCpu *c) { dl_on(); cpu_set_args(c, HB(1), 0, 0, 0); }
static void s_hb_nat0(MipsCpu *c) { dl_on(); cpu_set_args(c, HB(0), 0, 0, 0); }
static void s_hb_nat3(MipsCpu *c) { dl_on(); cpu_set_args(c, HB(3), 0, 0, 0); }
static void s_hb_nat2(MipsCpu *c) { dl_on(); cpu_set_args(c, HB(2), 0, 0, 0); }
static void s_hb_full(MipsCpu *c)  { hb(c, HB(1), 0, 1, 800, -1); }
static void s_hb_g2y(MipsCpu *c)   { hb(c, HB(1), 0, 1, 550, -1); }   /* 0.6875: ramp */
static void s_hb_yel(MipsCpu *c)   { hb(c, HB(3), 1, 1, -1, 400); }   /* 0.5 */
static void s_hb_y2r(MipsCpu *c)   { hb(c, HB(3), 1, 1, -1, 250); }   /* 0.3125: ramp */
static void s_hb_red(MipsCpu *c)   { hb(c, HB(1), 0, 1, 100, -1); }
static void s_hb_neg(MipsCpu *c)   { hb(c, HB(1), 0, 1, 0xFF00, -1); } /* health < 0 */
static void s_hb_edge08(MipsCpu *c){ hb(c, HB(1), 0, 1, 640, -1); }   /* exactly 0.8 */
static void s_hb_edge02(MipsCpu *c){ hb(c, HB(3), 1, 1, -1, 160); }   /* exactly 0.2 */
static void s_hb_over(MipsCpu *c)  { hb(c, HB(1), 0, 1, 0x7FFF, -1); } /* > full */
static void s_hb_kind2(MipsCpu *c) { hb(c, HB(3), 1, 2, -1, 700); }   /* kind other than 0/1 */
static void s_hb_pad(MipsCpu *c)   { hb(c, HB(2), 1, 0, -1, -1); WU16(HB(2) + 0x34, 2); }
static void s_hb_beyond(MipsCpu *c){ hb(c, HB(1), 2, 1, -1, -1); }    /* p2 of 2 players */
static void s_hb_wide(MipsCpu *c)  { hb(c, HB(1), 0, 1, 777, -1); WU16(HB(1) + 0x14, 0xFFF3); WU16(HB(1) + 0x16, 0xFFFB); } /* odd negative w/h */
static void s_hb_3p(MipsCpu *c)    { hb(c, HB(1), 2, 1, -1, -1); WU16(0x8014A108u, 3); WU16(PL(2) + 0x386, 333); }
/* designed perturbations of the threshold constants the ROM reads from image
 * B data (0x80394F54 = 0.8, 0x80394F60 = 0.2): reach IDO's float->unsigned
 * overflow paths (value in [2^31, 2^32) -> retry with bit 31; >= 2^32 -> -1)
 * and the NaN path */
static void hb_k(MipsCpu *c, uint32_t addr, float v, int hp)
{ hb(c, HB(1), 0, 1, hp, -1); WF32(addr, v); }
static void s_hb_c08_3e6(MipsCpu *c) { hb_k(c, 0x80394F54u, 3e6f, 700); }
static void s_hb_c02_1e7(MipsCpu *c) { hb_k(c, 0x80394F60u, -1e7f, 240); }
static void s_hb_4v(MipsCpu *c)    { hb(c, HB(1), 0, 1, 450, -1); WU16(0x80151AD0u, 4); }

/* ---------------- 0x80391650 status icons ---------------- */
static uint32_t slot650(MipsCpu *c) { return R32(c, 29) - 0x58 + 0x50; }
static void st(uint32_t p, uint32_t v) { WU32(PL(p) + 0x38C, v); }
static void s_650_nat(MipsCpu *c) { (void)c; }
static void s_650_armour(MipsCpu *c) { st(0, 1); st(1, 2); (void)c; }
static void s_650_both(MipsCpu *c) { st(0, 3); st(1, 0x0A); (void)c; }
static void s_650_keep_carry(MipsCpu *c) { st(0, 4); st(1, 8); WU32(slot650(c), 2); }
static void s_650_keep_carry1(MipsCpu *c) { st(0, 0x10); st(1, 1); WU32(slot650(c), 1); }
static void s_650_change(MipsCpu *c)
{   /* edit: viewport 0 shows kind 1 with a live object handle (created by a
       first REF-identical pass is not possible here: use handle 5) then the
       status becomes shield (2) -> release + recreate */
    WU16(0x80395CD0u, 1); WU16(0x80395CD2u, 5); st(0, 2); st(1, 0); (void)c;
}
static void s_650_clear(MipsCpu *c) { WU16(0x80395CD0u, 2); WU16(0x80395CD2u, 7); WU16(0x80395D04u, 1); WU16(0x80395D06u, 0xFFFF); st(0, 0); st(1, 1); (void)c; }
static void s_650_kept_handle(MipsCpu *c) { WU16(0x80395CD0u, 1); WU16(0x80395CD2u, 6); st(0, 1); st(1, 0); (void)c; }
static void s_650_none(MipsCpu *c) { WU16(0x80151AD0u, 0); (void)c; }
static void s_650_one(MipsCpu *c) { WU16(0x80151AD0u, 1); st(0, 2); (void)c; }
static void s_650_garbage(MipsCpu *c) { st(0, 4); st(1, 4); WU32(slot650(c), 0); }

/* ---------------- 0x80391864 weapon icons ---------------- */
static uint32_t slot864(MipsCpu *c) { return R32(c, 29) - 0x58 + 0x48; }
static void wk(uint32_t p, int k) { WU8(PL(p) + 0x384, (uint32_t)k); }
static void s_864_nat(MipsCpu *c) { (void)c; }
#define K864(a, b) static void s_864_k##a##_##b(MipsCpu *c) { wk(0, a); wk(1, b); (void)c; }
K864(0, 1) K864(2, 3) K864(4, 5) K864(6, 7) K864(7, 8)
static void s_864_k9(MipsCpu *c) { wk(0, 9); wk(1, 0x7F); WU32(slot864(c), 0xD9); }
static void s_864_k9b(MipsCpu *c) { wk(0, 3); wk(1, 10); WU32(slot864(c), 0x10); }
static void s_864_release(MipsCpu *c) { WU16(0x80395C00u, 2); WU16(0x80395C02u, 6); wk(0, 4); wk(1, 8); (void)c; }
static void s_864_keep(MipsCpu *c) { WU16(0x80395C00u, 7); WU16(0x80395C02u, 6); wk(0, 7); wk(1, 7); (void)c; }
static void s_864_none(MipsCpu *c) { WU16(0x80151AD0u, 0); (void)c; }
static void s_864_one(MipsCpu *c) { WU16(0x80151AD0u, 1); wk(0, 5); (void)c; }
static void s_864_to8(MipsCpu *c) { WU16(0x80395C00u, 3); WU16(0x80395C02u, 5); wk(0, 8); wk(1, 6); (void)c; }

/* ---------------- 0x80391B00 icons (gm 6 battle / gm 4 stunt) ---------------- */
static void coins_reset(void) { for (int v = 0; v < 4; v++) WU16(0x80395DA0u + 0x34u * (uint32_t)v, 0xFFFF); }
static void s_b00_nat(MipsCpu *c) { (void)c; }
static void s_b00_create(MipsCpu *c) { coins_reset(); wk(0, 2); st(1, 1); (void)c; }
static void s_b00_3p(MipsCpu *c) { coins_reset(); WU16(0x8014A108u, 3); WU8(0x8012E67Cu, 3); WU8(0x8012E67Du, 2); (void)c; }
static void s_b00_gm0(MipsCpu *c) { WU32(0x8014A110u, 0); (void)c; }
static void s_b00_noview(MipsCpu *c) { WU16(0x80151AD0u, 0); (void)c; }
/* stunt (gm 4) records 0x80152038 + 0x78p; ring 0x803950C0 + 0x2D0p */
#define SREC 0x80152038u
static void stunt_on(int nk, const int *kinds, int fresh)
{
    WU16(SREC, 1);
    WU16(SREC + 2, 1);
    WF32(SREC + 4, BF32(0x801543CCu) - 0.5f);   /* combo started 0.5 s ago */
    WU32(SREC + 0x74, fresh ? 0 : 1);
    for (int i = 0; i < nk; i++) {
        WU16(SREC + 0x20 + 2u * (uint32_t)kinds[i], (uint32_t)(i + 1));
        WU16(SREC + 0x34 + 2u * (uint32_t)kinds[i], (uint32_t)(i + 2));
    }
}
static void s_b00_stunt_idle(MipsCpu *c) { (void)c; }
static void s_b00_stunt_one(MipsCpu *c) { static const int k[] = { 3 }; stunt_on(1, k, 1); (void)c; }
static void s_b00_stunt_many(MipsCpu *c) { static const int k[] = { 0, 4, 9, 2 }; stunt_on(4, k, 0); (void)c; }
static void s_b00_stunt_all(MipsCpu *c) { static const int k[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9 }; stunt_on(10, k, 1); (void)c; }
static void s_b00_stunt_old(MipsCpu *c)
{   /* combo older than 0x80394F4C with +0x18 set: still drawn, alpha clamps to 0 */
    static const int k[] = { 1, 5 }; stunt_on(2, k, 1);
    WF32(SREC + 4, BF32(0x801543CCu) - 9.0f); WU32(SREC + 0x18, 1);
}
static void s_b00_stunt_expire(MipsCpu *c)
{   /* combo older than the window, +0x18 clear: record + ring reset */
    static const int k[] = { 1, 5 }; stunt_on(2, k, 1);
    WF32(SREC + 4, BF32(0x801543CCu) - 9.0f); WU32(SREC + 0x18, 0);
    WU16(0x803950C0u + 0x48u, 5); WU16(0x803950C0u + 0x48u + 2, 9);
}
static void s_b00_stunt_off(MipsCpu *c)
{   /* no combo (+0 = 0) and +0x18 set: nothing; +0x18 clear covered by idle */
    WU32(SREC + 0x18, 1); WU16(SREC + 0x34, 3); (void)c;
}
static void s_b00_stunt_existing(MipsCpu *c)
{   /* kind 4 already shown in slot 2 with a live handle (draw path), kind 6
       new with slot 0 holding a stale handle (0x80090770 re-skin path) */
    static const int k[] = { 4, 6 }; stunt_on(2, k, 0);
    uint32_t r = 0x803950C0u;
    WU16(r + 0x48 * 2, 4); WU16(r + 0x48 * 2 + 2, 9);
    WF32(r + 0x48 * 2 + 0x44, 0.2f);
    WU16(r + 2, 8);
    WU16(r + 0x3C + 0x48 * 2, 50); WU16(r + 0x3E + 0x48 * 2, 60);
    WU16(r + 0x40 + 0x48 * 2, 10); WU16(r + 0x42 + 0x48 * 2, 20);
}
static void s_b00_stunt_full(MipsCpu *c)
{   /* ring full of other kinds: no free slot, the last slot is animated */
    static const int k[] = { 9 }; stunt_on(1, k, 1);
    for (int i = 0; i < 10; i++) { WU16(0x803950C0u + 0x48u * (uint32_t)i, (uint32_t)(i % 9)); WU16(0x803950C2u + 0x48u * (uint32_t)i, (uint32_t)(10 + i)); }
}
static void s_b00_stunt_paused(MipsCpu *c) { static const int k[] = { 3 }; stunt_on(1, k, 1); WU32(0x801170FCu, 1); (void)c; }
static void s_b00_stunt_state(MipsCpu *c) { static const int k[] = { 3 }; stunt_on(1, k, 1); WU32(0x801174B4u, 0x00400002u); (void)c; }
static void s_b00_stunt_2v(MipsCpu *c)
{   static const int k[] = { 2, 7 }; stunt_on(2, k, 1);
    WU16(0x80151AD0u, 2); WU16(0x8014A108u, 2);
    for (int i = 0; i < 10; i++) WU16(0x803950C0u + 0x2D0u + 0x48u * (uint32_t)i, 11);
    WU16(SREC + 0x78, 1); WF32(SREC + 0x78 + 4, BF32(0x801543CCu) - 1.0f); WU16(SREC + 0x78 + 0x20 + 2, 4);
}
static void s_b00_stunt_3v(MipsCpu *c) { static const int k[] = { 2, 7, 8 }; stunt_on(3, k, 1); WU16(0x80151AD0u, 3); (void)c; }
static void s_b00_stunt_noalpha(MipsCpu *c) { static const int k[] = { 5 }; stunt_on(1, k, 1); WU16(SREC + 2, 0); (void)c; }
static void s_b00_stunt_np0(MipsCpu *c) { WU16(0x8014A108u, 0); (void)c; }

/* ---------------- 0x8038A408 scorch placement ---------------- */
static CandRet ad_8A408(MipsCpu *c) { b_8038A408_scorch_place(R32(c, 4), (s32)R32(c, 5), R32(c, 29) - 0xF8); return (CandRet){ 0, 0 }; }
#define CAR(i) (0x8014A250u + 0x808u * (uint32_t)(i))
static void sc(MipsCpu *c, int p, int car) { cpu_set_args(c, PL(p) + 8, (uint32_t)car, 0, 0); }
static void s_sc_p0(MipsCpu *c) { sc(c, 0, 0); }
static void s_sc_p1(MipsCpu *c) { sc(c, 1, 1); }
static void s_sc_lift(int k) { WF32(CAR(0) + 0x5EC + 4u * (uint32_t)k, 9.0f); }
static void s_sc_l0(MipsCpu *c) { sc(c, 0, 0); s_sc_lift(0); }
static void s_sc_l1(MipsCpu *c) { sc(c, 0, 0); s_sc_lift(1); }
static void s_sc_l2(MipsCpu *c) { sc(c, 0, 0); s_sc_lift(2); }
static void s_sc_l3(MipsCpu *c) { sc(c, 0, 0); s_sc_lift(3); }
/* the ring filled by the game's own code: the ROM 0x8038A408 itself is run
 * n times (in the oracle, on the start state shared by REF and CAND) */
static void sc_fill(MipsCpu *c, int n)
{
    MipsCpu t = *c;
    for (int i = 0; i < n; i++) { cpu_set_args(&t, PL(0) + 8, 0, 0, 0); mipsi_call(&t, 0x8038A408u, 50000000ull); }
}
static void s_sc_full(MipsCpu *c) { sc_fill(c, 32); sc(c, 0, 0); }
static void s_sc_full_wrap(MipsCpu *c) { sc_fill(c, 49); sc(c, 0, 0); }
/* designed position search: the first point of a grid around the player
 * (step 9 units, radius 270, heights +0/+20/+60) where the ROM's own run
 * takes the branch at `pc` (taken outcome); that position is written into
 * the player record and passed as a0. Deterministic; documented edit. */
static uint8_t g_scr[MIPSI_MEM_SIZE];
static int sc_search(MipsCpu *c, uint32_t pc, uint32_t player)
{
    static uint8_t cov[0x200];
    uint8_t *save = mipsi_mem;
    float x0 = BF32(PL(player) + 8), y0 = BF32(PL(player) + 12), z0 = BF32(PL(player) + 16);
    static const float hs[3] = { 0.0f, 20.0f, 60.0f };
    for (int hi = 0; hi < 3; hi++)
        for (int r = 0; r <= 30; r++)
            for (int ix = -r; ix <= r; ix++)
                for (int iz = -r; iz <= r; iz++) {
                    if (ix != -r && ix != r && iz != -r && iz != r) continue;
                    float x = x0 + 9.0f * (float)ix, y = y0 + hs[hi], z = z0 + 9.0f * (float)iz;
                    MipsCpu t = *c;
                    memcpy(g_scr, save, MIPSI_MEM_SIZE);
                    mipsi_mem = g_scr; bx_mem = g_scr;
                    WF32(PL(player) + 8, x); WF32(PL(player) + 12, y); WF32(PL(player) + 16, z);
                    memset(cov, 0, sizeof cov);
                    mipsi_cov = cov; mipsi_cov_lo = 0x8038A408u; mipsi_cov_hi = 0x8038A408u + 1220u;
                    cpu_set_args(&t, PL(player) + 8, player, 0, 0);
                    int rr = mipsi_call(&t, 0x8038A408u, 50000000ull);
                    mipsi_cov = NULL;
                    mipsi_mem = save; bx_mem = save;
                    if (rr == 0 && (cov[(pc - 0x8038A408u) >> 2] & 2)) {
                        WF32(PL(player) + 8, x); WF32(PL(player) + 12, y); WF32(PL(player) + 16, z);
                        return 1;
                    }
                }
    return 0;
}
#define SCS(nm, pc, pl) static void s_sc_##nm(MipsCpu *c) { if (!sc_search(c, pc, pl)) fprintf(stderr, "8A408 search " #nm " found nothing\n"); sc(c, pl, pl); }
SCS(dy01, 0x8038A5F0u, 0) SCS(d01, 0x8038A624u, 0) SCS(dy12, 0x8038A650u, 0) SCS(d12, 0x8038A680u, 0)
SCS(dy23, 0x8038A6ACu, 0) SCS(d23, 0x8038A6DCu, 0) SCS(dy30, 0x8038A708u, 0) SCS(d30, 0x8038A740u, 0)
SCS(dy01b, 0x8038A5F0u, 1) SCS(dy30b, 0x8038A708u, 1)
static void s_sc_fill_wrap(MipsCpu *c) { sc(c, 1, 1); WU8(0x80399A70u, 0); WU16(0x80399A72u, 24); }
static void s_sc_fill_mid(MipsCpu *c) { sc(c, 0, 0); WU8(0x80399A70u, 0); WU16(0x80399A72u, 22); }
static void s_sc_air(MipsCpu *c) { sc(c, 0, 0); WF32(PL(0) + 0xC, BF32(PL(0) + 0xC) + 500.0f); }
static void s_sc_spread(MipsCpu *c) { sc(c, 0, 0); WF32(PL(0) + 0xC, BF32(PL(0) + 0xC) + 3.5f); }

/* ---------------- 0x80392894 stunt score text ---------------- */
static CandRet ad_92894(MipsCpu *c) { return (CandRet){ (uint32_t)b_80392894_stunt_hud(R32(c, 4), R32(c, 29) - 0xB8), 0 }; }
/* ring icons built by the game's own 0x80391B00 (run in the oracle) */
static void run_b00(MipsCpu *c, int n) { MipsCpu t = *c; for (int i = 0; i < n; i++) mipsi_call(&t, 0x80391B00u, 50000000ull); }
static void s_sh_idle(MipsCpu *c) { dl_on(); (void)c; }
static void s_sh_combo(MipsCpu *c) { static const int k[] = { 0, 4, 9 }; stunt_on(3, k, 1); run_b00(c, 3); dl_on(); WU32(SREC + 0x10, 1234); WU32(SREC + 0x14, 98765); }
static void s_sh_combo2(MipsCpu *c)
{   /* +0x74 set, +2 clear: multiplier 3, stunt name 2, wings 1; bonus pending */
    static const int k[] = { 1, 2 }; stunt_on(2, k, 0); run_b00(c, 2); dl_on();
    WU16(SREC + 2, 0); WU32(SREC + 0x6C, 3); WU8(SREC + 0x67, 2); WU8(SREC + 0x65, 1);
    WU32(SREC + 0x70, 2); WU32(0x80395ED8u, 0xFFFFFFFFu);
}
static void s_sh_wings2(MipsCpu *c)
{   static const int k[] = { 6 }; stunt_on(1, k, 0); run_b00(c, 1); dl_on();
    WU16(SREC + 2, 0); WU32(SREC + 0x6C, 1); WU8(SREC + 0x67, 0); WU8(SREC + 0x65, 2);
    WU32(SREC + 0x70, 1); WU32(0x80395ED8u, 0xFFFFFFFEu);
}
static void s_sh_wings3(MipsCpu *c)
{   static const int k[] = { 6 }; stunt_on(1, k, 0); run_b00(c, 1); dl_on();
    WU16(SREC + 2, 0); WU32(SREC + 0x6C, 2); WU8(SREC + 0x67, 5); WU8(SREC + 0x65, 3);
    WU32(SREC + 0x70, 1); WU32(0x80395ED8u, 4);
}
static void s_sh_bonus0(MipsCpu *c) { dl_on(); WU32(SREC + 0x70, 3); WU32(0x80395ED8u, 0); WU32(SREC + 0x18, 1); (void)c; }
static void s_sh_alpha0(MipsCpu *c)
{   /* icons present but alpha 0 / count 0 / combo old with +0x18 set */
    static const int k[] = { 3, 8 }; stunt_on(2, k, 1); run_b00(c, 1); dl_on();
    WF32(0x803950C0u + 0x34, 0.0f); WU16(SREC + 0x34 + 16, 0);
    WF32(SREC + 4, BF32(0x801543CCu) - 9.0f); WU32(SREC + 0x18, 1);
}
static void s_sh_state(MipsCpu *c) { dl_on(); WU32(0x801174B4u, 0x00400004u); (void)c; }
static void s_sh_2p(MipsCpu *c)
{   static const int k[] = { 2, 7 }; stunt_on(2, k, 1);
    WU16(0x80151AD0u, 2); WU16(0x8014A108u, 2);
    for (int i = 0; i < 10; i++) WU16(0x803950C0u + 0x2D0u + 0x48u * (uint32_t)i, 11);
    WU16(SREC + 0x78, 1); WF32(SREC + 0x78 + 4, BF32(0x801543CCu) - 1.0f); WU16(SREC + 0x78 + 0x20 + 2, 4);
    run_b00(c, 2); dl_on(); WU32(SREC + 0x78 + 0x70, 1); WU32(0x80395EDCu, 0xFFFFFFFFu);
}
static void s_sh_np0(MipsCpu *c) { dl_on(); WU16(0x8014A108u, 0); (void)c; }

/* ---------------- 0x8010C974 dropped bomb ---------------- */
static CandRet ad_C974(MipsCpu *c) { b_8010C974_bomb(R32(c, 4), (s32)R32(c, 5), R32(c, 29) - 0x188); return (CandRet){ 0, 0 }; }
/* edit: a Battle-1 object record (0x8014D280, as the C7F4 cases) becomes the
 * bomb: flags +4 = 0, owner +0x65, age +0x68 = 0, state record +0x6C ->
 * 0x807F0200 (RDRAM above the game's data, zero in the dumps), position
 * +0x44 = the owner's; entity at 0x807F0100 (+0xC -> record). Later states
 * come from running the ROM handler itself k times first (the game's code). */
#define BOMB 0x8014D280u
#define BENT 0x807F0100u
static void bomb_make(int owner)
{
    WU8(BOMB + 4, 0); WU8(BOMB + 0x65, (uint32_t)owner); WF32(BOMB + 0x68, 0.0f);
    WU32(BOMB + 0x6C, 0x807F0200u);
    WF32(BOMB + 0x44, BF32(PL(owner) + 8)); WF32(BOMB + 0x48, BF32(PL(owner) + 12)); WF32(BOMB + 0x4C, BF32(PL(owner) + 16));
    WU32(BENT + 0xC, BOMB);
}
static void bomb_run(MipsCpu *c, int k)
{
    MipsCpu t = *c;
    for (int i = 0; i < k; i++) { cpu_set_args(&t, BENT, 1, 0, 0); mipsi_call(&t, 0x8010C974u, 50000000ull); }
}
static void bomb_case(MipsCpu *c, int owner, int k) { bomb_make(owner); bomb_run(c, k); cpu_set_args(c, BENT, 1, 0, 0); }
static void s_bomb_ev0(MipsCpu *c) { bomb_make(0); cpu_set_args(c, BENT, 0x10000, 0, 0); }   /* (s16)a1 == 0 */
static void s_bomb_paused(MipsCpu *c) { bomb_case(c, 0, 0); WU32(0x801170FCu, 1); }
static void s_bomb_init0(MipsCpu *c) { bomb_case(c, 0, 0); }
static void s_bomb_init1(MipsCpu *c) { bomb_case(c, 1, 0); }
static void s_bomb_full3(MipsCpu *c)
{   /* owner already has 3 bombs (designed table: ages 5, 9, 2 in slots 0,1,3) */
    bomb_case(c, 0, 0);
    WU32(0x80151528u + 0x10, 3);
    WU32(0x80151528u, 0x8014D300u); WF32(0x8014D300u + 0x68, 5.0f);
    WU32(0x80151528u + 4, 0x8014D380u); WF32(0x8014D380u + 0x68, 9.0f);
    WU32(0x80151528u + 8, 0);
    WU32(0x80151528u + 12, 0x8014D400u); WF32(0x8014D400u + 0x68, 2.0f);
}
static void s_bomb_full3b(MipsCpu *c)
{   /* oldest in the last slot; slot 0 empty */
    bomb_case(c, 1, 0);
    uint32_t t = 0x80151528u + 20;
    WU32(t + 0x10, 3); WU32(t, 0);
    WU32(t + 4, 0x8014D300u); WF32(0x8014D300u + 0x68, 1.0f);
    WU32(t + 8, 0x8014D380u); WF32(0x8014D380u + 0x68, 3.0f);
    WU32(t + 12, 0x8014D400u); WF32(0x8014D400u + 0x68, 7.0f);
}
static void s_bomb_full3z(MipsCpu *c)
{   /* 3 bombs, all ages 0: no slot is forced; table full -> no free slot */
    bomb_case(c, 0, 0);
    WU32(0x80151528u + 0x10, 3);
    for (int i = 0; i < 4; i++) { WU32(0x80151528u + 4u * (uint32_t)i, 0x8014D300u + 0x80u * (uint32_t)i); WF32(0x8014D300u + 0x80u * (uint32_t)i + 0x68, 0.0f); }
}
#define BOMBK(k) static void s_bomb_f##k(MipsCpu *c) { bomb_case(c, 0, k); }
BOMBK(1) BOMBK(4) BOMBK(8) BOMBK(16) BOMBK(21) BOMBK(26) BOMBK(31) BOMBK(46) BOMBK(70)
static void s_bomb_age(MipsCpu *c) { bomb_case(c, 0, 3); WF32(BOMB + 0x68, 130.0f); }
static void s_bomb_age1(MipsCpu *c) { bomb_case(c, 1, 9); WF32(BOMB + 0x68, 119.99f); }
static void s_bomb_flag4(MipsCpu *c) { bomb_case(c, 0, 2); WU8(BOMB + 4, BU8(BOMB + 4) | 4); }
static void s_bomb_noflag2(MipsCpu *c) { bomb_case(c, 1, 2); WU8(BOMB + 4, 1); }
static void s_bomb_list(MipsCpu *c)
{   /* two list nodes in 0x80151AA8's active list naming the bomb: built by the
       ROM pool allocator 0x8008E3C0 on that list, then pointed at the bomb */
    bomb_case(c, 0, 2);
    MipsCpu t = *c;
    for (int i = 0; i < 3; i++) {
        cpu_set_args(&t, 0x80151AA8u, 0, 0, 0);
        if (mipsi_call(&t, 0x8008E3C0u, 1000000ull) == 0 && (uint32_t)t.r[2]) WU32((uint32_t)t.r[2] + 4, i == 1 ? 0x8014D300u : BOMB);
    }
    WF32(BOMB + 0x68, 125.0f);
}

#define BS  "battle_start.bin.gz"
#define BK2 "battle_k2.bin.gz"
#define BK3 "battle_k3.bin.gz"
#define RT1 "race_t1.bin.gz"
#define ST1 "m64-stunt/stunt1_t04.bin"
#define ST2 "m64-stunt/stunt2_t08.bin"
#define ST3 "m64-stunt/stunt3_t02.bin"
#define CB3 "m64-content/battle3_race.bin"
#define CB6 "m64-content/battle7_race.bin"

const Case g_cases2[] = {
    /* 0x80392FE4 health bar */
    { "92FE4_nat_p0k1",      BK2, 0x80392FE4, 0, 0, s_hb_nat1,  ad_92FE4, RET_V0, 0 },
    { "92FE4_nat_p0k0",      BK2, 0x80392FE4, 0, 0, s_hb_nat0,  ad_92FE4, RET_V0, 0 },
    { "92FE4_nat_p1k1",      BS,  0x80392FE4, 0, 0, s_hb_nat3,  ad_92FE4, RET_V0, 0 },
    { "92FE4_nat_p1k0",      BK3, 0x80392FE4, 0, 0, s_hb_nat2,  ad_92FE4, RET_V0, 0 },
    { "92FE4_full",          BS,  0x80392FE4, 0, 0, s_hb_full,  ad_92FE4, RET_V0, 0 },
    { "92FE4_green_yellow",  BS,  0x80392FE4, 0, 0, s_hb_g2y,   ad_92FE4, RET_V0, 1 },
    { "92FE4_yellow",        BK2, 0x80392FE4, 0, 0, s_hb_yel,   ad_92FE4, RET_V0, 1 },
    { "92FE4_yellow_red",    BK2, 0x80392FE4, 0, 0, s_hb_y2r,   ad_92FE4, RET_V0, 1 },
    { "92FE4_red",           BK3, 0x80392FE4, 0, 0, s_hb_red,   ad_92FE4, RET_V0, 1 },
    { "92FE4_negative",      BK3, 0x80392FE4, 0, 0, s_hb_neg,   ad_92FE4, RET_V0, 1 },
    { "92FE4_edge08",        BS,  0x80392FE4, 0, 0, s_hb_edge08, ad_92FE4, RET_V0, 1 },
    { "92FE4_edge02",        BS,  0x80392FE4, 0, 0, s_hb_edge02, ad_92FE4, RET_V0, 1 },
    { "92FE4_over",          BK2, 0x80392FE4, 0, 0, s_hb_over,  ad_92FE4, RET_V0, 1 },
    { "92FE4_kind2",         BK2, 0x80392FE4, 0, 0, s_hb_kind2, ad_92FE4, RET_V0, 1 },
    { "92FE4_pad",           BS,  0x80392FE4, 0, 0, s_hb_pad,   ad_92FE4, RET_V0, 1 },
    { "92FE4_beyond",        BK2, 0x80392FE4, 0, 0, s_hb_beyond, ad_92FE4, RET_V0, 1 },
    { "92FE4_negwh",         BS,  0x80392FE4, 0, 0, s_hb_wide,  ad_92FE4, RET_V0, 1 },
    { "92FE4_3p",            BK3, 0x80392FE4, 0, 0, s_hb_3p,    ad_92FE4, RET_V0, 1 },
    { "92FE4_4views",        BK3, 0x80392FE4, 0, 0, s_hb_4v,    ad_92FE4, RET_V0, 1 },
    { "92FE4_c08_3e6",       BS,  0x80392FE4, 0, 0, s_hb_c08_3e6, ad_92FE4, RET_V0, 1 },
    { "92FE4_c02_1e7",       BS,  0x80392FE4, 0, 0, s_hb_c02_1e7, ad_92FE4, RET_V0, 1 },
    { "92FE4_content_b3",    CB3, 0x80392FE4, 0, 0, s_hb_g2y,   ad_92FE4, RET_V0, 1 },
    /* 0x80391650 status icons */
    { "91650_nat_k2",        BK2, 0x80391650, 0, 0, s_650_nat,  ad_91650, RET_V0, 0 },
    { "91650_armour_shield", BS,  0x80391650, 0, 0, s_650_armour, ad_91650, RET_V0, 1 },
    { "91650_both_bits",     BK2, 0x80391650, 0, 0, s_650_both, ad_91650, RET_V0, 1 },
    { "91650_keep_carry2",   BK3, 0x80391650, 0, 0, s_650_keep_carry, ad_91650, RET_V0, 1 },
    { "91650_keep_carry1",   BS,  0x80391650, 0, 0, s_650_keep_carry1, ad_91650, RET_V0, 1 },
    { "91650_change",        BK2, 0x80391650, 0, 0, s_650_change, ad_91650, RET_V0, 1 },
    { "91650_clear",         BK3, 0x80391650, 0, 0, s_650_clear, ad_91650, RET_V0, 1 },
    { "91650_kept_handle",   BS,  0x80391650, 0, 0, s_650_kept_handle, ad_91650, RET_V0, 0 },
    { "91650_noview",        BS,  0x80391650, 0, 0, s_650_none, ad_91650, RET_V0, 0 },
    { "91650_one_view",      CB6, 0x80391650, 0, 0, s_650_one,  ad_91650, RET_V0, 1 },
    { "91650_garbage0",      CB3, 0x80391650, 0, 0, s_650_garbage, ad_91650, RET_V0, 1 },
    /* 0x80391864 weapon icons */
    { "91864_nat_k2",        BK2, 0x80391864, 0, 0, s_864_nat,  ad_91864, RET_V0, 0 },
    { "91864_k0_k1",         BS,  0x80391864, 0, 0, s_864_k0_1, ad_91864, RET_V0, 1 },
    { "91864_k2_k3",         BK2, 0x80391864, 0, 0, s_864_k2_3, ad_91864, RET_V0, 1 },
    { "91864_k4_k5",         BK3, 0x80391864, 0, 0, s_864_k4_5, ad_91864, RET_V0, 1 },
    { "91864_k6_k7",         BS,  0x80391864, 0, 0, s_864_k6_7, ad_91864, RET_V0, 1 },
    { "91864_k7_k8",         CB3, 0x80391864, 0, 0, s_864_k7_8, ad_91864, RET_V0, 1 },
    { "91864_k9_carry",      BK2, 0x80391864, 0, 0, s_864_k9,   ad_91864, RET_V0, 1 },
    { "91864_k10_carry",     BS,  0x80391864, 0, 0, s_864_k9b,  ad_91864, RET_V0, 1 },
    { "91864_release",       BK3, 0x80391864, 0, 0, s_864_release, ad_91864, RET_V0, 1 },
    { "91864_keep",          BK2, 0x80391864, 0, 0, s_864_keep, ad_91864, RET_V0, 1 },
    { "91864_noview",        BS,  0x80391864, 0, 0, s_864_none, ad_91864, RET_V0, 0 },
    { "91864_one_view",      CB6, 0x80391864, 0, 0, s_864_one,  ad_91864, RET_V0, 1 },
    { "91864_to_none",       BK2, 0x80391864, 0, 0, s_864_to8,  ad_91864, RET_V0, 1 },
    /* 0x80391B00 battle + stunt icons */
    { "91B00_nat_k2",        BK2, 0x80391B00, 0, 0, s_b00_nat,  ad_91B00, RET_NONE, 0 },
    { "91B00_create",        BS,  0x80391B00, 0, 0, s_b00_create, ad_91B00, RET_NONE, 1 },
    { "91B00_3p_teams",      BK3, 0x80391B00, 0, 0, s_b00_3p,   ad_91B00, RET_NONE, 1 },
    { "91B00_gm0",           BK2, 0x80391B00, 0, 0, s_b00_gm0,  ad_91B00, RET_NONE, 0 },
    { "91B00_noview",        BS,  0x80391B00, 0, 0, s_b00_noview, ad_91B00, RET_NONE, 0 },
    { "91B00_content_b6",    CB6, 0x80391B00, 0, 0, s_b00_create, ad_91B00, RET_NONE, 1 },
    { "91B00_race",          RT1, 0x80391B00, 0, 0, s_b00_nat,  ad_91B00, RET_NONE, 0 },
    { "91B00_stunt_idle",    ST1, 0x80391B00, 0, 0, s_b00_stunt_idle, ad_91B00, RET_NONE, 0 },
    { "91B00_stunt_one",     ST1, 0x80391B00, 0, 0, s_b00_stunt_one, ad_91B00, RET_NONE, 1 },
    { "91B00_stunt_many",    ST2, 0x80391B00, 0, 0, s_b00_stunt_many, ad_91B00, RET_NONE, 1 },
    { "91B00_stunt_all",     ST3, 0x80391B00, 0, 0, s_b00_stunt_all, ad_91B00, RET_NONE, 1 },
    { "91B00_stunt_old",     ST1, 0x80391B00, 0, 0, s_b00_stunt_old, ad_91B00, RET_NONE, 1 },
    { "91B00_stunt_expire",  ST2, 0x80391B00, 0, 0, s_b00_stunt_expire, ad_91B00, RET_NONE, 1 },
    { "91B00_stunt_off",     ST3, 0x80391B00, 0, 0, s_b00_stunt_off, ad_91B00, RET_NONE, 0 },
    { "91B00_stunt_existing",ST1, 0x80391B00, 0, 0, s_b00_stunt_existing, ad_91B00, RET_NONE, 1 },
    { "91B00_stunt_full",    ST2, 0x80391B00, 0, 0, s_b00_stunt_full, ad_91B00, RET_NONE, 1 },
    { "91B00_stunt_paused",  ST3, 0x80391B00, 0, 0, s_b00_stunt_paused, ad_91B00, RET_NONE, 0 },
    { "91B00_stunt_state",   ST1, 0x80391B00, 0, 0, s_b00_stunt_state, ad_91B00, RET_NONE, 0 },
    { "91B00_stunt_2views",  ST2, 0x80391B00, 0, 0, s_b00_stunt_2v, ad_91B00, RET_NONE, 1 },
    { "91B00_stunt_3views",  ST3, 0x80391B00, 0, 0, s_b00_stunt_3v, ad_91B00, RET_NONE, 1 },
    { "91B00_stunt_noalpha", ST1, 0x80391B00, 0, 0, s_b00_stunt_noalpha, ad_91B00, RET_NONE, 1 },
    { "91B00_stunt_np0",     ST2, 0x80391B00, 0, 0, s_b00_stunt_np0, ad_91B00, RET_NONE, 0 },
    /* 0x8038A408 scorch placement */
    { "8A408_p0_start",      BS,  0x8038A408, 0, 0, s_sc_p0, ad_8A408, RET_NONE, 0 },
    { "8A408_p1_k2",         BK2, 0x8038A408, 0, 0, s_sc_p1, ad_8A408, RET_NONE, 0 },
    { "8A408_p0_k3",         BK3, 0x8038A408, 0, 0, s_sc_p0, ad_8A408, RET_NONE, 0 },
    { "8A408_lift0",         BS,  0x8038A408, 0, 0, s_sc_l0, ad_8A408, RET_NONE, 0 },
    { "8A408_lift1",         BS,  0x8038A408, 0, 0, s_sc_l1, ad_8A408, RET_NONE, 0 },
    { "8A408_lift2",         BS,  0x8038A408, 0, 0, s_sc_l2, ad_8A408, RET_NONE, 0 },
    { "8A408_lift3",         BS,  0x8038A408, 0, 0, s_sc_l3, ad_8A408, RET_NONE, 0 },
    { "8A408_full",          BK2, 0x8038A408, 0, 0, s_sc_full, ad_8A408, RET_NONE, 0 },
    { "8A408_full_wrap",     BK3, 0x8038A408, 0, 0, s_sc_full_wrap, ad_8A408, RET_NONE, 0 },
    { "8A408_fill_wrap",     BS,  0x8038A408, 0, 0, s_sc_fill_wrap, ad_8A408, RET_NONE, 0 },
    { "8A408_fill_mid",      BK2, 0x8038A408, 0, 0, s_sc_fill_mid, ad_8A408, RET_NONE, 0 },
    { "8A408_air",           BS,  0x8038A408, 0, 0, s_sc_air, ad_8A408, RET_NONE, 0 },
    { "8A408_spread",        BK3, 0x8038A408, 0, 0, s_sc_spread, ad_8A408, RET_NONE, 0 },
    { "8A408_race",          RT1, 0x8038A408, 0, 0, s_sc_p0, ad_8A408, RET_NONE, 0 },
    { "8A408_stunt1",        ST1, 0x8038A408, 0, 0, s_sc_p0, ad_8A408, RET_NONE, 0 },
    { "8A408_stunt2",        ST2, 0x8038A408, 0, 0, s_sc_p0, ad_8A408, RET_NONE, 0 },
    { "8A408_stunt3",        ST3, 0x8038A408, 0, 0, s_sc_p0, ad_8A408, RET_NONE, 0 },
    { "8A408_b3",            CB3, 0x8038A408, 0, 0, s_sc_p0, ad_8A408, RET_NONE, 0 },
    { "8A408_b6",            CB6, 0x8038A408, 0, 0, s_sc_p0, ad_8A408, RET_NONE, 0 },
    { "8A408_dy01",          BS,  0x8038A408, 0, 0, s_sc_dy01, ad_8A408, RET_NONE, 0 },
    { "8A408_d01",           BS,  0x8038A408, 0, 0, s_sc_d01, ad_8A408, RET_NONE, 0 },
    { "8A408_dy12",          BK2, 0x8038A408, 0, 0, s_sc_dy12, ad_8A408, RET_NONE, 0 },
    { "8A408_d12",           BK2, 0x8038A408, 0, 0, s_sc_d12, ad_8A408, RET_NONE, 0 },
    { "8A408_dy23",          ST1, 0x8038A408, 0, 0, s_sc_dy23, ad_8A408, RET_NONE, 0 },
    { "8A408_d23",           ST1, 0x8038A408, 0, 0, s_sc_d23, ad_8A408, RET_NONE, 0 },
    { "8A408_dy30",          ST2, 0x8038A408, 0, 0, s_sc_dy30, ad_8A408, RET_NONE, 0 },
    { "8A408_d30",           ST2, 0x8038A408, 0, 0, s_sc_d30, ad_8A408, RET_NONE, 0 },
    { "8A408_dy01_p1",       BK3, 0x8038A408, 0, 0, s_sc_dy01b, ad_8A408, RET_NONE, 0 },
    { "8A408_dy30_p1",       BK3, 0x8038A408, 0, 0, s_sc_dy30b, ad_8A408, RET_NONE, 0 },
    /* 0x80392894 stunt score text */
    { "92894_idle",          ST1, 0x80392894, 0, 0, s_sh_idle, ad_92894, RET_V0, 1 },
    { "92894_combo",         ST1, 0x80392894, 0, 0, s_sh_combo, ad_92894, RET_V0, 1 },
    { "92894_combo2",        ST2, 0x80392894, 0, 0, s_sh_combo2, ad_92894, RET_V0, 1 },
    { "92894_wings2",        ST3, 0x80392894, 0, 0, s_sh_wings2, ad_92894, RET_V0, 1 },
    { "92894_wings3",        ST1, 0x80392894, 0, 0, s_sh_wings3, ad_92894, RET_V0, 1 },
    { "92894_bonus0",        ST2, 0x80392894, 0, 0, s_sh_bonus0, ad_92894, RET_V0, 1 },
    { "92894_alpha0",        ST3, 0x80392894, 0, 0, s_sh_alpha0, ad_92894, RET_V0, 1 },
    { "92894_state",         ST1, 0x80392894, 0, 0, s_sh_state, ad_92894, RET_V0, 0 },
    { "92894_2p",            ST2, 0x80392894, 0, 0, s_sh_2p, ad_92894, RET_V0, 1 },
    { "92894_np0",           ST3, 0x80392894, 0, 0, s_sh_np0, ad_92894, RET_V0, 1 },
    { "92894_battle",        BK2, 0x80392894, 0, 0, s_sh_idle, ad_92894, RET_V0, 1 },
    /* 0x8010C974 dropped bomb */
    { "C974_event0",         BS,  0x8010C974, 0, 0, s_bomb_ev0, ad_C974, RET_NONE, 0 },
    { "C974_paused",         BK2, 0x8010C974, 0, 0, s_bomb_paused, ad_C974, RET_NONE, 0 },
    { "C974_init_p0",        BS,  0x8010C974, 0, 0, s_bomb_init0, ad_C974, RET_NONE, 1 },
    { "C974_init_p1",        BK2, 0x8010C974, 0, 0, s_bomb_init1, ad_C974, RET_NONE, 1 },
    { "C974_full3",          BK3, 0x8010C974, 0, 0, s_bomb_full3, ad_C974, RET_NONE, 1 },
    { "C974_full3_last",     BS,  0x8010C974, 0, 0, s_bomb_full3b, ad_C974, RET_NONE, 1 },
    { "C974_full3_zero",     BK2, 0x8010C974, 0, 0, s_bomb_full3z, ad_C974, RET_NONE, 1 },
    { "C974_frame1",         BS,  0x8010C974, 0, 0, s_bomb_f1, ad_C974, RET_NONE, 1 },
    { "C974_frame4",         BK2, 0x8010C974, 0, 0, s_bomb_f4, ad_C974, RET_NONE, 1 },
    { "C974_frame8",         BK3, 0x8010C974, 0, 0, s_bomb_f8, ad_C974, RET_NONE, 1 },
    { "C974_frame16",        BS,  0x8010C974, 0, 0, s_bomb_f16, ad_C974, RET_NONE, 1 },
    { "C974_frame21",        BK2, 0x8010C974, 0, 0, s_bomb_f21, ad_C974, RET_NONE, 1 },
    { "C974_frame26",        BK3, 0x8010C974, 0, 0, s_bomb_f26, ad_C974, RET_NONE, 1 },
    { "C974_frame31",        BS,  0x8010C974, 0, 0, s_bomb_f31, ad_C974, RET_NONE, 1 },
    { "C974_frame46",        BK2, 0x8010C974, 0, 0, s_bomb_f46, ad_C974, RET_NONE, 1 },
    { "C974_frame70",        BK3, 0x8010C974, 0, 0, s_bomb_f70, ad_C974, RET_NONE, 1 },
    { "C974_explode_age",    BS,  0x8010C974, 0, 0, s_bomb_age, ad_C974, RET_NONE, 1 },
    { "C974_age_119",        BK2, 0x8010C974, 0, 0, s_bomb_age1, ad_C974, RET_NONE, 1 },
    { "C974_explode_flag4",  BK3, 0x8010C974, 0, 0, s_bomb_flag4, ad_C974, RET_NONE, 1 },
    { "C974_explode_noflag2",BS,  0x8010C974, 0, 0, s_bomb_noflag2, ad_C974, RET_NONE, 1 },
    { "C974_explode_list",   BK2, 0x8010C974, 0, 0, s_bomb_list, ad_C974, RET_NONE, 1 },
    { 0 }
};
