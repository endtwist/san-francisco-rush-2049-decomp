/* game/frontend/fe10_carsetup.c — front-end overlay (image A): the
 * car-select set-up 0x803A0FD8 (frame 0xD0; saves only ra: s0..s7 / fp and
 * f20 / f22 / f24 are clobbered and every s-register is re-established after
 * each overlay call), hand-ported 1:1 from the ROM disassembly
 * (tools/playable/mdis.py 0x803A0FD8 fn --dump game/frontend/fixtures/car.bin.gz),
 * lane fe10 (docs/076). Called by the car-select handler 0x803A1EAC while
 * s8 0x803B28A8 == 0. Every ROM store and call is kept, in ROM order; every
 * value is read from the mirror (no ROM data compiled in). The per-player
 * pointers the ROM keeps in its frame (sp + 0x2C..0xB4) are kept there too.
 *
 * Behaviour (ROM order):
 *   0x803A0498 (ghost-list helper); resource requests 0x80097798 (id, 0, 0, 0,
 *   0): 0x3E; attract (s8 0x80156994): 0x50, 0x3D; else venue (s8
 *   0x8014978C) < 6 ? 0x51 : 0x50. s8 0x803BA02C = 0. Per player p:
 *   0x803B28B8[p] = 0 (w), 0x803BA048[p] = 1 (b), 0x803BA038[p] = 1 (w),
 *   0x803BA028[p] = 0 (b), 0x803BA1D0[p] = -1 (w), 0x8039D300 (p) (the
 *   player's colour products). Per player the car-order list (row p of the
 *   13-byte table 0x803B9FD8, count s16 0x803BA020[p] = 0 then appended):
 *   the 13 cars of the list 0x803B3010. 48 x 0x800A7D6C () -> 0x803B9AA0[k].
 *   0x800C9BE0 (); u8 0x80146180..83 = 0; f32 0x80154188 = 90.0;
 *   0x800A5A40 (); s16 0x80151AD0 = players (3 -> 4); game mode (s32
 *   0x8014A110) 2: s8 0x803BA00C = 3, 0x80151AD0 = 4, and unless attract
 *   0x803BA00C = 1, 0x80151AD0 = 2. 0x800A6404 (s16 0x80151AD0). The camera
 *   floats 0x803B25A8..C4: 1.0, f32 [0x803B9720 | 0x803B972C], 40.0, 0.0,
 *   [0x803B9724 | 0x803B9730], [0x803B9728 | 0x803B9734], 15.0, 11.25 (the
 *   first set when 0x80151AD0 == 1). 0x800BB140 (1), 0x800B2928 (1),
 *   0x800B8374 (); 4 x 0x800B3B4C (-20, 0, -10, 10, 0xC0, 0, 0, 0) ->
 *   0x803B9FC0[k].
 *   Per player p (record r = 0x8014A118 + 0x4C p, profile r+0x48):
 *     0x8008D6B0 (0x8011418C, 0x803B9E40 + 0x60 p / 0x803B9E70 + 0x60 p);
 *     two objects (string ids 0x803B85B0 / 0x803B85BC -> 0x80092E2C (id, 0,
 *     language - 1, 1) -> 0x8008E398 (str, matrix, -1, 0x40000 / 0)) ->
 *     0x803B25CC + 8 p + 0 / + 4; 0x8008AE8C (h, 1, 15) each; 0x8008B0D8 (h,
 *     0, mode 2 ? 15 : 1 << p) each; matrix +0x28 / +0x58 = 2.0, +0x2C / +0x5C
 *     = 15.0, +0x24 / +0x54 = 0; 0x8039FF04 (player in the caller's sp + 0).
 *     Per car c 0..12: the profile's 12 option values 0x800CDA60 (profile,
 *     c, k) into the 13-byte tables (row p + 1) 0x8011103C (k 0),
 *     0x80111080 / 0x8011119C / 0x80111230 (k 1..3, each stepped down while
 *     the unlock test 0x800F7604 / 0x800F75D0 / 0x800F75B0 (p, v) says 0,
 *     floor 0, written back by 0x800C7578 (profile, c, k, v)), 0x8011128C (k
 *     4, at most 1 unless game mode 4), 0x80111604 / 0x80111648 / 0x8011168C
 *     / 0x8011157C / 0x801115C0 (k 5..9); k 10 / 11 as v / 100 + 0.75 into
 *     the f32 tables 0x801112DC / 0x801113E0 (row p + 1), replaced by row 0
 *     when s8 0x801407D0 == 0.
 *     The car: 0x800CDE88 (profile) -> s8 0x803B9FD0[p], stepped down (0 ->
 *     12) while 0x800F7620 (p, car) says 0; its index in the car-order list
 *     -> s8 0x803B9FD4[p] (not found: p + 1, the car = list[p + 1],
 *     0x800CCA04 (profile, car)); s16 0x803BA018[p] = -1; 0x8039E3BC (player
 *     in t4: the unlocked-car list); the list's 12-byte slots 0x803B9BC8 +
 *     156 p (+8 s8 slot - index wrapped by the count, +9 13 p + car, +4 f32
 *     0x803B973C). u8 r+0x42 = 6 in game mode 6, else 0x800CDDE8 (profile)
 *     stepped by -2 while 0x800F75EC (p, v) says 0; row p + 1 of 0x80110E78
 *     (13 cars) = r+0x42.
 *   0x800B37E8 (0, 0, 0x803B2AB8, 0x26) -> 0x803B28AC; 0x800B82C8 (),
 *   0x800B811C (), 0x800B6138 (); s8 0x803B28A8 = 1 (set up).
 * Globals: 0x8014A108 s16 players, 0x80140BDC u8 language.
 *
 * fe10-mutate targets: carsetup ; funcs: cda,unlock_fix,req,fe_car_setup */
#include "runtime/pp_rt.h"

#define CI(addr, sig, lbl, n, ...) pp_call_i(addr, sig, lbl, n, ##__VA_ARGS__)
#define CV(addr, sig, lbl, n, ...) pp_call_v(addr, sig, lbl, n, ##__VA_ARGS__)
#define A pp_ai

#define ATTR  0x80156994u
#define VENUE 0x8014978Cu
#define MODE  0x8014A110u
#define NPL   0x8014A108u
#define REC0  0x8014A118u
#define LANG  0x80140BDCu
#define LS(o) pp_ld_u32(fp + (o))   /* a pointer the ROM keeps in its frame */

/* 0x800CDA60 (profile of record rec, car c, option k) */
static u32 cda(u32 rec, s32 c, s32 k)
{
    return CI(0x800CDA60u, "iii", "profile_car_part_get", 3, A(pp_ld_u32(rec + 0x48)), A((u32)c & 0xFFu), A((u32)k));
}

/* the s8 option byte at a, while the unlock test fn (p, v) says 0: v - 1,
 * at -1 -> 0 and stop */
static void unlock_fix(u32 fn, const char *lbl, s32 p, u32 a)
{
    if (CI(fn, "ii", lbl, 2, A((u32)p), A((u32)(s32)pp_ld_s8(a))) != 0) return;
    for (;;) {
        pp_st_u8(a, (u8)(pp_ld_s8(a) - 1));
        s32 v = pp_ld_s8(a);
        if (v < 0) { pp_st_u8(a, 0); return; }
        if (CI(fn, "ii", lbl, 2, A((u32)p), A((u32)v)) != 0) return;
    }
}

static u32 req(u32 id)
{
    return CI(0x80097798u, "iiiii", "res_request", 5, A(id), A(0), A(0), A(0), A(0));
}

void fe_car_setup(void)
{
    PP_FRAME_ROM(fp, 0xD0);
    CV(0x803A0498u, "", "fe_car_ghosts", 0);
    req(0x3E);
    if (pp_ld_s8(ATTR) != 0) {
        req(0x50);
        req(0x3D);
    } else if (pp_ld_s8(VENUE) >= 6) req(0x50);
    else req(0x51);

    s32 n = pp_ld_s16(NPL), p = 0;
    pp_st_u8(0x803BA02Cu, 0);
    if (n > 0) {
        do {
            pp_st_u32(0x803B28B8u + 4u * (u32)p, 0);
            pp_st_u8(0x803BA048u + (u32)p, 1);
            pp_st_u32(0x803BA038u + 4u * (u32)p, 1);
            pp_st_u8(0x803BA028u + (u32)p, 0);
            pp_st_u32(0x803BA1D0u + 4u * (u32)p, 0xFFFFFFFFu);
            CV(0x8039D300u, "i", "fe_car_stat_factors", 1, A((u32)p));
            n = pp_ld_s16(NPL);
            p++;
        } while (p < n);
        p = 0;
    }
    if (n > 0) {
        /* the car-order list of each player: the 13 cars of 0x803B3010 */
        do {
            u32 cnt = 0x803BA020u + 2u * (u32)p, row = 0x803B9FD8u + 13u * (u32)p;
            pp_st_s16(cnt, 0);
            for (u32 j = 0; j != 13; j++) {
                s32 v = pp_ld_s16(cnt);
                pp_st_u8(row + (u32)v, (u8)pp_ld_s8(0x803B3010u + j));
                pp_st_s16(cnt, (s16)(v + 1));
            }
            p++;
        } while (p < n);
    }
    for (u32 a = 0x803B9AA0u; a != 0x803B9B60u; a += 4)
        pp_st_u32(a, CI(0x800A7D6Cu, "", "xform_alloc", 0));
    CV(0x800C9BE0u, "", "init_state_begin", 0);
    pp_st_u8(0x80146180u, 0);
    pp_st_u8(0x80146181u, 0);
    pp_st_u8(0x80146182u, 0);
    pp_st_u8(0x80146183u, 0);
    pp_st_f32(0x80154188u, 90.0f);
    CV(0x800A5A40u, "", "viewport_fullscreen_set", 0);
    pp_st_s16(0x80151AD0u, pp_ld_s16(NPL));
    if (pp_ld_s16(0x80151AD0u) == 3) pp_st_s16(0x80151AD0u, 4);
    if (pp_ld_s32(MODE) == 2) {
        s32 attr = pp_ld_s8(ATTR);
        pp_st_u8(0x803BA00Cu, 3);
        pp_st_s16(0x80151AD0u, 4);
        if (attr == 0) {
            pp_st_u8(0x803BA00Cu, 1);
            pp_st_s16(0x80151AD0u, 2);
        }
    }
    CI(0x800A6404u, "i", "car_render_full", 1, A((u32)(s32)pp_ld_s16(0x80151AD0u)));
    {
        /* camera floats: rodata 0x803B9720.. (1 view) / 0x803B972C.. (else) */
        u32 k = pp_ld_s16(0x80151AD0u) == 1 ? 0x803B9720u : 0x803B972Cu;
        pp_st_f32(0x803B25A8u, 1.0f);
        pp_st_f32(0x803B25ACu, pp_ld_f32(k));
        pp_st_f32(0x803B25B0u, 40.0f);
        pp_st_f32(0x803B25B4u, 0.0f);
        pp_st_f32(0x803B25B8u, pp_ld_f32(k + 4));
        pp_st_f32(0x803B25BCu, pp_ld_f32(k + 8));
        pp_st_f32(0x803B25C0u, 15.0f);
        pp_st_f32(0x803B25C4u, 11.25f);
    }
    CV(0x800BB140u, "i", "car_slots_shuffle_load", 1, A(1));
    CV(0x800B2928u, "i", "sfx_position_3d", 1, A(1));
    CV(0x800B8374u, "", "particle_lifetime_set", 0);
    for (u32 a = 0x803B9FC0u; a < 0x803B9FD0u; a += 4)
        pp_st_u32(a, CI(0x800B3B4Cu, "iiiiiiii", "ui_box_create", 8, A((u32)-20), A(0), A((u32)-10), A(10),
                        A(0xC0), A(0), A(0), A(0)));

    p = 0;
    if (pp_ld_s16(NPL) <= 0) goto done;
    pp_st_u32(fp + 0xA8, 0x803B9E70u);
    pp_st_u32(fp + 0xA4, 0x803B25CCu);
    pp_st_u32(fp + 0xA0, 0x8011103Cu);
    pp_st_u32(fp + 0xB4, 0x803BA020u);
    pp_st_u32(fp + 0x98, 0x80111080u);
    pp_st_u32(fp + 0x7C, 0x8011128Cu);
    pp_st_u32(fp + 0x84, 0x80111230u);
    pp_st_u32(fp + 0x8C, 0x8011119Cu);
    pp_st_u32(fp + 0x6C, 0x80111648u);
    pp_st_u32(fp + 0x64, 0x8011168Cu);
    pp_st_u32(fp + 0x5C, 0x8011157Cu);
    pp_st_u32(fp + 0x74, 0x80111604u);
    pp_st_u32(fp + 0x54, 0x801115C0u);
    pp_st_u32(fp + 0x3C, 0x803B9FD0u);
    pp_st_u32(fp + 0x44, 0x801113E0u);
    pp_st_u32(fp + 0x4C, 0x801112DCu);
    pp_st_u32(fp + 0x34, 0x803BA018u);
    pp_st_u32(fp + 0x30, 0x80110E78u);
    pp_st_u32(fp + 0x2C, 0x80110E78u);
    pp_st_u32(fp + 0x38, 0x803B9FD4u);
    pp_st_u32(fp + 0xAC, 0x803B9E40u);
    u32 rec = REC0;   /* s6 */
    do {
        CV(0x8008D6B0u, "ii", "math_utility", 2, A(0x8011418Cu), A(LS(0xAC)));
        CV(0x8008D6B0u, "ii", "math_utility", 2, A(0x8011418Cu), A(LS(0xA8)));
        /* the two objects: 0x8008E398 returns the handle (registry 'v' is
         * wrong, docs/072: the ROM stores its v0) */
        s32 lang = (s8)(pp_ld_u8(LANG) - 1);
        u32 s = CI(0x80092E2Cu, "iiii", "string_copy_format", 4, A(0x803B85B0u), A(0), A((u32)lang), A(1));
        u32 h = CI(0x8008E398u, "iiii", "object_create_s16", 4, A(s), A(LS(0xAC)), A(0xFFFFFFFFu), A(0x40000u));
        pp_st_u32(LS(0xA4), h);
        lang = (s8)(pp_ld_u8(LANG) - 1);
        s = CI(0x80092E2Cu, "iiii", "string_copy_format", 4, A(0x803B85BCu), A(0), A((u32)lang), A(1));
        h = CI(0x8008E398u, "iiii", "object_create_s16", 4, A(s), A(LS(0xA8)), A(0xFFFFFFFFu), A(0));
        pp_st_u32(LS(0xA4) + 4, h);
        CV(0x8008AE8Cu, "iii", "scene_node_hide", 3, A(pp_ld_u32(LS(0xA4))), A(1), A(15));
        CV(0x8008AE8Cu, "iii", "scene_node_hide", 3, A(pp_ld_u32(LS(0xA4) + 4)), A(1), A(15));
        if (pp_ld_s32(MODE) == 2) {
            CV(0x8008B0D8u, "iii", "scene_node_show", 3, A(pp_ld_u32(LS(0xA4))), A(0), A(15));
            CV(0x8008B0D8u, "iii", "scene_node_show", 3, A(pp_ld_u32(LS(0xA4) + 4)), A(0), A(15));
        } else {
            u32 m = 1u << ((u32)p & 31);
            CV(0x8008B0D8u, "iii", "scene_node_show", 3, A(pp_ld_u32(LS(0xA4))), A(0), A(m));
            CV(0x8008B0D8u, "iii", "scene_node_show", 3, A(pp_ld_u32(LS(0xA4) + 4)), A(0), A(m));
        }
        {
            u32 mx = LS(0xAC);
            /* sp + 0: 0x8039FF04 reads its player as the byte at its caller's sp + 3 */
            pp_st_u32(fp + 0, (u32)p);
            pp_st_u32(fp + 0xC8, (u32)p);
            pp_st_u32(fp + 0xBC, rec);
            pp_st_f32(mx + 0x28, 2.0f);
            pp_st_f32(mx + 0x58, 2.0f);
            pp_st_f32(mx + 0x2C, 15.0f);
            pp_st_f32(mx + 0x5C, 15.0f);
            pp_st_f32(mx + 0x24, 0.0f);
            pp_st_f32(mx + 0x54, 0.0f);
            CV(0x8039FF04u, "", "fe_car_rows_setup", 0);
        }
        pp_st_u32(fp + 0x9C, LS(0xA0));
        pp_st_u32(fp + 0x70, LS(0x74));
        pp_st_u32(fp + 0x68, LS(0x6C));
        pp_st_u32(fp + 0x60, LS(0x64));
        f32 f24 = pp_ld_f32(0x803B973Cu);
        p = (s32)LS(0xC8);
        rec = LS(0xBC);
        u32 s0 = LS(0x98), s1 = LS(0x8C), s2 = LS(0x84), s7 = LS(0x7C), fo = 0;
        pp_st_u32(fp + 0x40, LS(0x44));
        pp_st_u32(fp + 0x48, LS(0x4C));
        pp_st_u32(fp + 0x50, LS(0x54));
        pp_st_u32(fp + 0x58, LS(0x5C));
        for (s32 c = 0; c < 13; c++) {
            pp_st_u8(LS(0x9C) + 0xD, (u8)cda(rec, c, 0));
            pp_st_u8(s0 + 0xD, (u8)cda(rec, c, 1));
            unlock_fix(0x800F7604u, "unl_engine_unlocked", p, s0 + 0xD);
            CV(0x800C7578u, "iiii", "profile_car_part_set", 4, A(pp_ld_u32(rec + 0x48)), A((u32)c & 0xFFu), A(1), A((u32)(s32)pp_ld_s8(s0 + 0xD)));
            pp_st_u8(s1 + 0xD, (u8)cda(rec, c, 2));
            unlock_fix(0x800F75D0u, "unl_tire_unlocked", p, s1 + 0xD);
            CV(0x800C7578u, "iiii", "profile_car_part_set", 4, A(pp_ld_u32(rec + 0x48)), A((u32)c & 0xFFu), A(2), A((u32)(s32)pp_ld_s8(s1 + 0xD)));
            pp_st_u8(s2 + 0xD, (u8)cda(rec, c, 3));
            unlock_fix(0x800F75B0u, "unl_frame_unlocked", p, s2 + 0xD);
            CV(0x800C7578u, "iiii", "profile_car_part_set", 4, A(pp_ld_u32(rec + 0x48)), A((u32)c & 0xFFu), A(3), A((u32)(s32)pp_ld_s8(s2 + 0xD)));
            pp_st_u8(s7 + 0xD, (u8)cda(rec, c, 4));
            if (pp_ld_s32(MODE) != 4 && pp_ld_s8(s7 + 0xD) >= 2) pp_st_u8(s7 + 0xD, 1);
            pp_st_u8(LS(0x70) + 0xD, (u8)cda(rec, c, 5));
            pp_st_u8(LS(0x68) + 0xD, (u8)cda(rec, c, 6));
            pp_st_u8(LS(0x60) + 0xD, (u8)cda(rec, c, 7));
            pp_st_u8(LS(0x58) + 0xD, (u8)cda(rec, c, 8));
            pp_st_u8(LS(0x50) + 0xD, (u8)cda(rec, c, 9));
            pp_st_f32(LS(0x48) + 0x34, (f32)(s32)cda(rec, c, 10) / 100.0f + 0.75f);
            pp_st_f32(LS(0x40) + 0x34, (f32)(s32)cda(rec, c, 11) / 100.0f + 0.75f);
            s0++; s1++; s2++; s7++;
            if (pp_ld_s8(0x801407D0u) == 0) {
                pp_st_f32(LS(0x48) + 0x34, pp_ld_f32(0x801112DCu + fo));
                pp_st_f32(LS(0x40) + 0x34, pp_ld_f32(0x801113E0u + fo));
            }
            pp_st_u32(fp + 0x70, LS(0x70) + 1);
            pp_st_u32(fp + 0x9C, LS(0x9C) + 1);
            pp_st_u32(fp + 0x68, LS(0x68) + 1);
            pp_st_u32(fp + 0x60, LS(0x60) + 1);
            pp_st_u32(fp + 0x50, LS(0x50) + 1);
            pp_st_u32(fp + 0x58, LS(0x58) + 1);
            pp_st_u32(fp + 0x48, LS(0x48) + 4);
            pp_st_u32(fp + 0x40, LS(0x40) + 4);
            fo += 4;
        }
        /* the player's car: stepped down (0 -> 12) until 0x800F7620 accepts it */
        pp_st_u8(LS(0x3C), (u8)CI(0x800CDE88u, "i", "profile_car_get", 1, A(pp_ld_u32(rec + 0x48))));
        if (CI(0x800F7620u, "ii", "unl_car_unlocked", 2, A((u32)p), A((u32)(s32)pp_ld_s8(LS(0x3C)))) == 0) {
            do {
                s32 v = pp_ld_s8(LS(0x3C));
                if (v != 0) pp_st_u8(LS(0x3C), (u8)(v - 1));
                else pp_st_u8(LS(0x3C), 12);
            } while (CI(0x800F7620u, "ii", "unl_car_unlocked", 2, A((u32)p), A((u32)(s32)pp_ld_s8(LS(0x3C)))) == 0);
        }
        /* its index in the car-order list */
        {
            pp_st_u8(LS(0x38), 0);
            s32 i = pp_ld_s8(LS(0x38));
            s32 cnt = pp_ld_s16(LS(0xB4));
            u32 row = 0x803B9FD8u + 13u * (u32)p;
            if (i < cnt) {
                s32 car = pp_ld_s8(LS(0x3C));
                while (car != pp_ld_s8(row + (u32)i)) {
                    pp_st_u8(LS(0x38), (u8)(i + 1));
                    i = pp_ld_s8(LS(0x38));
                    if (i >= cnt) break;
                }
            }
            if (i >= cnt) {
                pp_st_u8(LS(0x38), (u8)(p + 1));
                pp_st_u8(LS(0x3C), (u8)pp_ld_s8(row + (u32)(s32)pp_ld_s8(LS(0x38))));
                CV(0x800CCA04u, "ii", "profile_car_set", 2, A(pp_ld_u32(rec + 0x48)), A(pp_ld_u8(LS(0x3C))));
            }
        }
        pp_st_s16(LS(0x34), -1);
        /* 0x8039E3BC takes the player in t4 (IPA map 8039E3BC=t4) */
        CV(0x8039E3BCu, "i", "fe_car_rows_build", 1, A((u32)p));
        {
            s32 cnt = pp_ld_s16(LS(0xB4));
            if (cnt > 0) {
                s32 a0 = -pp_ld_s8(LS(0x38)), k = 0;
                u32 v0 = 0x803B9BC8u + 156u * (u32)p, a1 = 0x803B9FD8u + 13u * (u32)p;
                do {
                    pp_st_u8(v0 + 8, (u8)a0);
                    s32 a2 = pp_ld_s8(v0 + 8);
                    k++;
                    if (a2 < 0) pp_st_u8(v0 + 8, (u8)(a2 + cnt));
                    a0++;
                    pp_st_u8(v0 + 9, (u8)(pp_ld_s8(a1) + 13 * p));
                    pp_st_f32(v0 + 4, f24);
                    v0 += 12;
                    a1++;
                } while (k < cnt);
            }
        }
        if (pp_ld_s32(MODE) == 6) pp_st_u8(rec + 0x42, 6);
        else {
            u32 v = CI(0x800CDDE8u, "i", "profile_colour_get", 1, A(pp_ld_u32(rec + 0x48)));
            pp_st_u8(rec + 0x42, (u8)v);
            if (CI(0x800F75ECu, "ii", "unl_trans_unlocked", 2, A((u32)p), A(v & 0xFFu)) == 0) {
                for (;;) {
                    u32 t = pp_ld_u8(rec + 0x42) - 2u;
                    pp_st_u8(rec + 0x42, (u8)t);
                    /* (bgez on a value & 0xFF: never negative; the ROM's +2 fix-up
                     * arm is dead code) */
                    if (CI(0x800F75ECu, "ii", "unl_trans_unlocked", 2, A((u32)p), A(t & 0xFFu)) != 0) break;
                }
            }
        }
        {
            u32 a0r = LS(0x30), a2r = LS(0x2C);
            u8 b = pp_ld_u8(rec + 0x42);
            pp_st_u8(a2r + 0xD, b);
            u32 v = a0r + 1;
            for (s32 s5 = 1; s5 != 13; s5 += 4) {
                pp_st_u8(v + 0xE, b);
                pp_st_u8(v + 0xF, b);
                pp_st_u8(v + 0x10, b);
                v += 4;
                pp_st_u8(v + 9, b);
            }
            pp_st_u32(fp + 0xAC, LS(0xAC) + 0x60);
            pp_st_u32(fp + 0xB4, LS(0xB4) + 2);
            pp_st_u32(fp + 0xA4, LS(0xA4) + 8);
            pp_st_u32(fp + 0xA8, LS(0xA8) + 0x60);
            pp_st_u32(fp + 0x98, LS(0x98) + 13);
            pp_st_u32(fp + 0xA0, LS(0xA0) + 13);
            pp_st_u32(fp + 0x84, LS(0x84) + 13);
            pp_st_u32(fp + 0x8C, LS(0x8C) + 13);
            pp_st_u32(fp + 0x74, LS(0x74) + 13);
            pp_st_u32(fp + 0x7C, LS(0x7C) + 13);
            pp_st_u32(fp + 0x64, LS(0x64) + 13);
            pp_st_u32(fp + 0x6C, LS(0x6C) + 13);
            pp_st_u32(fp + 0x54, LS(0x54) + 13);
            pp_st_u32(fp + 0x5C, LS(0x5C) + 13);
            pp_st_u32(fp + 0x44, LS(0x44) + 0x34);
            pp_st_u32(fp + 0x4C, LS(0x4C) + 0x34);
            pp_st_u32(fp + 0x3C, LS(0x3C) + 1);
            pp_st_u32(fp + 0x34, LS(0x34) + 2);
            pp_st_u32(fp + 0x2C, a2r + 13);
            pp_st_u32(fp + 0x38, LS(0x38) + 1);
            pp_st_u32(fp + 0x30, a0r + 13);
        }
        p++;
        rec += 0x4C;
    } while (p < pp_ld_s16(NPL));
done:
    pp_st_u32(0x803B28ACu, CI(0x800B37E8u, "iiii", "NewMultiBlit", 4, A(0), A(0), A(0x803B2AB8u), A(0x26)));
    CV(0x800B82C8u, "", "particle_velocity_set", 0);
    CV(0x800B811Cu, "", "Effects_UpdateEmitters", 0);
    CV(0x800B6138u, "", "entity_audio_update", 0);
    pp_st_u8(0x803B28A8u, 1);
}
