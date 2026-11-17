/* game/frontend/fe10_carfns2.c — front-end overlay (image A): the car-select
 * per-frame function 0x8039EF08 and its overlay callees 0x80390DCC, 0x80390BC0,
 * 0x8039ED20, 0x8039E444, 0x80390A28, hand-ported 1:1 from the ROM disassembly
 * (tools/playable/mdis.py ADDR fn --dump game/frontend/fixtures/car.bin.gz),
 * lane fe10 (docs/076). Every ROM store and call is kept, in ROM order; every
 * value is read from the mirror (no ROM data compiled in; float constants of
 * the overlay .rodata read with pp_ld_f32, lui-immediates as literals). Callees
 * that are separate ROM functions (the overlay statics of this file included)
 * are called through pp_call. Registered for image A (origin 'A') by
 * game/frontend/fe10_adapters.c (fe10_carfns2_entries[]).
 *
 * Interfaces (only 0x8039EF08 is called from outside this group; every other
 * function has its callers here, so the implicit inputs are explicit C args):
 *   0x8039EF08 ()                         frame 0xF8, saves only ra (clobbers s0..s7 / fp, f20..f30)
 *   0x80390DCC (car, slot, r, g, b, mask_word, vec, mtx, alpha)  o32, 9 words (a0..a3, sp+0x10..0x20)
 *   0x80390BC0 (car, car % 13, out) -> 1 found / allocated, 0 table full
 *   0x8039ED20 (flag)                     clobbers s0..s2
 *   0x8039E444 (player)                   the player in s6 (oracle argregs s6); clobbers s0..s7 / fp, f20..f30
 *   0x80390A28 (car, slot)                car in a0, slot in s3 (oracle argregs a0,s3); spills both to its
 *                                         caller's sp + 0 / + 4; clobbers s0..s7 / fp, f20 / f22
 *
 * Data (p = player, k = car-list entry):
 *   0x803B9BC8 + 0x9C p + 12 k  car-list entries: +0 f32 highlight 0..1, +4 f32 heading, +9 s8 car id
 *   0x803BA020 s16 [p] car-list length  0x803B9FD4 s8 [p] car-list index  0x803B9FD0 s8 [p] car
 *   0x803BA028 s8 [p] confirmed         0x803BA030 s32 frames since the last change
 *   0x803B28B0 s16 [p] (row kind 15)    0x803B28B8 s32 [p] cursor row  0x803BA060 s32 [p][19] row kind
 *   0x803B9E40 + 0x60 p two 0x30-byte matrices (the name boards)
 *   0x803BA00C s8 extra slot count (mode 2)  0x8015269C u32 [k] slots 1..  0x803BA018 s16 [k] car shown
 *   0x803BA2F0 + 24 car model slots: +0 s8 shown, +1 s8 hide pending, +2 s8 sound on, +3 s8 sound
 *     allocated, +4 sound handle, +8..+A colour, +C s32 tyre, +10 / +14 f32 the two option floats
 *   0x803BA230 16 x 12-byte sound records: +0 handle, +4 s8 in use, +5 s8 car
 *   0x80139320 + 64 car  car model records (+0 model, +2 sound, +0x10 model, +0x12.. parts, +0x1E wheels)
 *   0x803B2618 + 0x23C p  11 x 0x34-byte stat bars (+0 s16 object, +2 s16 value, +4 matrix)
 *   0x803B2600 u16 [11] bar kind (jump table 0x803B962C), 0x803B25EC u32 [kind] format strings
 *   0x803B25C8 s32 header object (-1 none)  0x803B2880 u8 header alpha  0x803B2868.. / 0x803B2890.. u8 xyz
 *   0x803B9674 / 78 / 7C f32 -pi, pi, 2 pi (reloaded from 0x803B96F4 / F0 / EC after 0x8039E444)
 * Globals: 0x8014A108 s16 players, 0x8014A110 s32 game mode, 0x80151AD0 s16 views,
 * 0x8002EB94 f32 frame time, 0x801164BE s16, 0x8012E67C s8 [p] team, 0x80138664 u8 [team] colour,
 * 0x80111611 / 0x80111655 / 0x80111699 colour bytes [13 p + car], 0x801112DC / 0x801113E0 f32 option
 * tables (+0x34 + 52 p + 4 car), 0x80111310 / 0x80111414 (= the same rows), 0x8011418C identity matrix.
 *
 * fe10-mutate targets: carfrm,carmodel,carsnd,cartint,carstats,carwheels,carsndrel ; funcs: fe_car_snd_release,wheels_part,fe_car_wheels,fe_car_snd_alloc,fe_car_model,fe_car_tint,stat_value,stat_place,fe_car_stats,wrap_pi,fe_car_frame */
#include "runtime/pp_rt.h"
#include <string.h>

#define CI(addr, sig, lbl, n, ...) pp_call_i(addr, sig, lbl, n, ##__VA_ARGS__)
#define CV(addr, sig, lbl, n, ...) pp_call_v(addr, sig, lbl, n, ##__VA_ARGS__)
#define A pp_ai
#define F pp_af

#define NPL    0x8014A108u
#define MODE   0x8014A110u
#define VIEWS  0x80151AD0u
#define DT     0x8002EB94u
#define IDMTX  0x8011418Cu
#define CARMDL(c) (0x80139320u + ((u32)(s32)(c) << 6))
#define MODEL_I(c) ((u32)(s32)pp_ld_s16(fp + (c)))

/* ---- 0x80390A28 (frame 0x18): the four wheels of car model `car` --------
 * car in a0, slot in s3 (both spilled to the caller's sp + 0 / + 4). For
 * wheel i 0..3: the part object 0x8008B3A0 (s16 at car record +0x1E + 4 i)
 * gets its position from the wheel table (*(0x80110D08 + 4 (car % 13)) +
 * 0x70 + 12 i: x, y + 1.25, z), then its scale: f32 option table (wheels
 * 0, 1: 0x801112DC, 2, 3: 0x801113E0) + 0x34 + 52 slot + 4 (car % 13);
 * exactly 1.0 -> 0x8008D6B0 (identity, part), else 0x8008B32C (identity,
 * part, v). */
static void wheels_part(u32 v0, u32 tbl, s32 i, u32 opt)
{
    u32 v1 = tbl + 12u * (u32)i;
    pp_st_f32(v0 + 0x24, pp_ld_f32(v1 + 0x70));
    pp_st_f32(v0 + 0x28, pp_ld_f32(v1 + 0x74) + 1.25f);
    pp_st_f32(v0 + 0x2C, pp_ld_f32(v1 + 0x78));
    f32 f0 = pp_ld_f32(opt);
    if (f0 == 1.0f) CV(0x8008D6B0u, "ii", "math_utility", 2, A(IDMTX), A(v0));
    else CV(0x8008B32Cu, "iif", "mat3_scale", 3, A(IDMTX), A(v0), F(f0));
}
void fe_car_wheels(u32 a0, u32 s3)
{
    PP_FRAME_ROM(fp, 0x18);
    pp_st_u32(fp + 0x18, a0);
    s32 car = (s16)a0;
    u32 s2 = (u32)(s32)(s16)pp_rem_s32(car, 13) << 2;
    pp_st_u32(fp + 0x1C, s3);
    s32 slot = (s16)s3;
    u32 s5 = ((u32)car << 6) + 0x80139320u;
    u32 s4 = pp_ld_u32(0x80110D08u + s2);
    for (s32 i = 0; i < 4; i = (s16)(i + 1)) {
        u32 v0 = CI(0x8008B3A0u, "i", "scene_node_matrix_get", 1, A((u32)(s32)pp_ld_s16(s5 + 4u * (u32)i + 0x1E)));
        u32 row = 52u * (u32)slot + s2 + 0x34;
        wheels_part(v0, s4, i, (i < 2 ? 0x801112DCu : 0x801113E0u) + row);
    }
}

/* ---- 0x80390BC0 (frame 0x30): the sound record of car `car` -------------
 * (car, car % 13, out). The 16 records 0x803BA230: one of this car in use ->
 * *out = its handle, 1. Else the first record of this car, else the first
 * free one (s8 +5 < 0; none: return 0) gets +5 = car; then 0x80097798
 * (0x58 + car % 13, 1, 1, 0, 0) -> its handle and *out; +4 = 1; s16
 * 0x80142B08 [car] = handle; 0x800BB02C (car, car % 13, 0); return 1. */
s32 fe_car_snd_alloc(u32 a0, u32 a1, u32 a2)
{
    PP_FRAME_ROM(fp, 0x30);
    s32 t0 = (s16)a0;
    pp_st_u32(fp + 0x30, a0);
    pp_st_u32(fp + 0x34, a1);
    u32 t1 = a2;
    u32 v1 = 0x803BA230u;
    for (s32 i = 0; i < 16; i++, v1 += 12)
        if (t0 == pp_ld_s8(v1 + 5) && pp_ld_s8(v1 + 4) != 0) {
            pp_st_u32(t1, pp_ld_u32(v1));
            return 1;
        }
    s32 v0 = 0;
    for (v1 = 0x803BA230u; v0 != 16; v0++, v1 += 12)
        if (t0 == pp_ld_s8(v1 + 5)) break;
    if (v0 == 16) {
        for (v0 = 0, v1 = 0x803BA230u; v0 != 16; v0++, v1 += 12)
            if (pp_ld_s8(v1 + 5) < 0) break;
        if (v0 == 16) return 0;
        pp_st_u8(0x803BA235u + 12u * (u32)v0, (u8)t0);
    }
    v1 = 0x803BA230u + 12u * (u32)v0;
    pp_st_u32(fp + 0x20, v1);
    pp_st_u16(fp + 0x32, (u16)t0);
    pp_st_u32(fp + 0x38, t1);
    u32 h = CI(0x80097798u, "iiiii", "res_request", 5, A((u32)(pp_ld_s16(fp + 0x36) + 0x58)), A(1), A(1), A(0), A(0));
    v1 = pp_ld_u32(fp + 0x20);
    t1 = pp_ld_u32(fp + 0x38);
    s32 a0b = pp_ld_s16(fp + 0x32);
    pp_st_u32(v1, h);
    pp_st_u32(t1, h);
    u32 t8 = pp_ld_u32(v1);
    pp_st_u8(v1 + 4, 1);
    pp_st_u16(0x80142B08u + ((u32)a0b << 1), (u16)t8);
    CV(0x800BB02Cu, "iii", "car_model_slot_init", 3, A((u32)a0b), A((u32)(s32)pp_ld_s16(fp + 0x36)), A(0));
    return 1;
}

/* ---- 0x80390DCC (frame 0xE8): one car model of the car select -----------
 * (car a0, slot a1, colour r / g / b a2 / a3 / sp+0x10 (low bytes), s16
 * sp+0x14, vector sp+0x18, matrix sp+0x1C, alpha sp+0x20 (low byte)).
 * Mask (sp + 0xC0): slot 0..3 -> 1 / 2 / 4 / 8, with fewer than 3 views
 * (0x80151AD0) slot 2 -> 0 and 3 -> 1; another slot leaves the frame word
 * as it is (the ROM reads it uninitialised). Model slot s = 0x803BA2F0 + 24
 * car.
 * alpha 0 (hide): not hidden yet (+1 == 0): +1 = 1, 0x8008AE8C (model, 0,
 *   mask). Else with a sound (+4 != -1) still playing (0x800AC898) and the
 *   model shown (+0): 0x80390D2C (car), the slot reset (+0 / +2 / +3 = 0, +4 =
 *   -1, +8..+A = -1, +C = -1, +14 / +10 = -1.0), 0x80090228 (record sound,
 *   1), the record's words +0..+14, +1C..+28 = 0.
 * alpha != 0 (show): no sound yet (+3 == 0): +3 = 0x80390BC0 (car, car % 13,
 *   s + 4). Else with the sound playing: +2 == 0 -> +2 = 1, 0x800B2828 (car,
 *   car % 13, s16 0x80142B08 [car]); not shown (+0 == 0): +0 = 1, +1 = 0,
 *   0x800B15B4 (car, mask, 0), 0x8008B0D8 (model, 1, mask), 0x8008AE8C
 *   (+0x10 model, 1, mask), the wheels 0x80390A28 (car, slot), 0x800B2658
 *   (car % 13, slot, s16 sp+0x14); hide pending (+1): 0x8008B0D8 (model, 0,
 *   mask), +1 = 0. Colour changed (+8..+A): 0x800B10D4 (car, car % 13, r,
 *   g, b), +8..+A = r, g, b. 0x80092FE0 (car, sp + 0xB8: the word 0x803B65B4
 *   read at entry, its last byte = alpha); the matrix -> sp + 0xC4
 *   (0x8008D6B0), column 1 scaled by f32 0x801106C0 [s8 0x801613AB] when
 *   that is != 0; 0x8008D6FC (record sound, vector, sp + 0xC4). Tyre (s8
 *   0x80111589 [13 slot + car % 13]) changed (+C): +C = it, 0x8008D870 (s16
 *   +0x1E, 0x80143F68 [tyre + 3], -1) unless attract or venue 0..5, then
 *   (attract 0 and venue 0..5) 0x8008D870 (+0x1E, *0x80143FA8, -1). The two
 *   option floats (0x80111310 / 0x80111414 + 52 slot + 4 (car % 13)) differ
 *   from +10 / +14: copied, the wheels again. Then the model's flags
 *   (0x8012E700 + 68 model) lose 0x10 and 0x20, +4 = 0. */
void fe_car_model(u32 a0, u32 a1, u32 a2, u32 a3, u32 a4, u32 a5, u32 a6, u32 a7, u32 a8)
{
    PP_FRAME_ROM(fp, 0xE8);
    s32 t0 = (s16)a0;
    s32 views = pp_ld_s16(VIEWS);
    u32 w65b4 = pp_ld_u32(0x803B65B4u);
    s32 m = (s16)a1;
    pp_st_u32(fp + 0xEC, a1);
    pp_st_u32(fp + 0xE8, a0);
    pp_st_u32(fp + 0xF0, a2);
    pp_st_u32(fp + 0xF4, a3);
    pp_st_u32(fp + 0xB8, w65b4);
    if (views < 3) {
        if (m == 2) m = 0;
        if (m == 3) m = 1;
    }
    switch (m) {
    case 0: pp_st_u16(fp + 0xC0, 1); break;
    case 1: pp_st_u16(fp + 0xC0, 2); break;
    case 2: pp_st_u16(fp + 0xC0, 4); break;
    case 3: pp_st_u16(fp + 0xC0, 8); break;
    default: break;   /* sp + 0xC0 not written: whatever the frame holds */
    }
    u32 s0 = 0x803BA2F0u + 24u * (u32)t0;
    if ((u8)a8 == 0) {
        if (pp_ld_s8(s0 + 1) == 0) {
            pp_st_u8(s0 + 1, 1);
            CV(0x8008AE8Cu, "iii", "scene_node_hide", 3, A(pp_ld_u32(CARMDL(t0))), A(0), A(MODEL_I(0xC0)));
            return;
        }
        u32 h = pp_ld_u32(s0 + 4);
        if (h == 0xFFFFFFFFu) return;
        pp_st_u16(fp + 0xEA, (u16)t0);
        if (CI(0x800AC898u, "i", "player_state_get", 1, A(h)) == 0) return;
        if (pp_ld_s8(s0) == 0) return;
        CV(0x80390D2Cu, "i", "fe_car_80390D2C", 1, A(MODEL_I(0xEA)));
        u32 v1 = CARMDL(pp_ld_s16(fp + 0xEA));
        pp_st_u8(s0, 0);
        pp_st_u8(s0 + 2, 0);
        pp_st_u32(s0 + 4, 0xFFFFFFFFu);
        pp_st_u8(s0 + 3, 0);
        pp_st_u8(s0 + 8, 0xFF);
        pp_st_u8(s0 + 9, 0xFF);
        pp_st_u8(s0 + 0xA, 0xFF);
        pp_st_u32(s0 + 0xC, 0xFFFFFFFFu);
        u32 snd = (u32)(s32)pp_ld_s16(v1 + 2);
        pp_st_u32(fp + 0x6C, v1);
        pp_st_f32(s0 + 0x14, -1.0f);
        pp_st_f32(s0 + 0x10, -1.0f);
        CV(0x80090228u, "ii", "scene_node_release", 2, A(snd), A(1));
        v1 = pp_ld_u32(fp + 0x6C);
        pp_st_u32(v1, 0);
        pp_st_u32(v1 + 4, 0);
        pp_st_u32(v1 + 8, 0);
        pp_st_u32(v1 + 0xC, 0);
        pp_st_u32(v1 + 0x10, 0);
        pp_st_u32(v1 + 0x14, 0);
        pp_st_u32(v1 + 0x1C, 0);
        pp_st_u32(v1 + 0x20, 0);
        pp_st_u32(v1 + 0x24, 0);
        pp_st_u32(v1 + 0x28, 0);
        return;
    }
    if (pp_ld_s8(s0 + 3) == 0) {
        u32 v = CI(0x80390BC0u, "iii", "fe_car_snd_alloc", 3, A((u32)t0), A((u32)(s32)(s16)pp_rem_s32(t0, 13)), A(s0 + 4));
        pp_st_u8(s0 + 3, (u8)v);
        return;
    }
    u32 h = pp_ld_u32(s0 + 4);
    pp_st_u16(fp + 0xEE, (u16)m);
    pp_st_u16(fp + 0xEA, (u16)t0);
    if (CI(0x800AC898u, "i", "player_state_get", 1, A(h)) == 0) return;
    if (pp_ld_s8(s0 + 2) == 0) {
        s32 c = pp_ld_s16(fp + 0xEA);
        s32 r = (s16)pp_rem_s32(c, 13);
        pp_st_u8(s0 + 2, 1);
        CV(0x800B2828u, "iii", "sfx_volume_set", 3, A((u32)c), A((u32)r), A((u32)(s32)pp_ld_s16(0x80142B08u + ((u32)c << 1))));
    }
    s32 t1 = pp_ld_s16(fp + 0xEA);
    s32 shown = pp_ld_s8(s0);
    pp_st_u32(fp + 0x5C, (u32)(s32)(s16)pp_rem_s32(t1, 13));
    u32 v1;
    if (shown == 0) {
        pp_st_u8(s0, 1);
        pp_st_u8(s0 + 1, 0);
        CV(0x800B15B4u, "iii", "car_model_build", 3, A((u32)t1), A(MODEL_I(0xC0)), A(0));
        v1 = CARMDL(pp_ld_s16(fp + 0xEA));
        u32 mdl = pp_ld_u32(v1);
        pp_st_u32(fp + 0x6C, v1);
        CV(0x8008B0D8u, "iii", "scene_node_show", 3, A(mdl), A(1), A(MODEL_I(0xC0)));
        v1 = pp_ld_u32(fp + 0x6C);
        CV(0x8008AE8Cu, "iii", "scene_node_hide", 3, A(pp_ld_u32(v1 + 0x10)), A(1), A(MODEL_I(0xC0)));
        u32 c = MODEL_I(0xEA), sl = MODEL_I(0xEE);
        pp_st_u32(fp + 0x70, s0);
        CV(0x80390A28u, "ii", "fe_car_wheels", 2, A(c), A(sl));
        s0 = pp_ld_u32(fp + 0x70);
        CV(0x800B2658u, "iii", "sfx_stop", 3, A(MODEL_I(0x5E)), A(MODEL_I(0xEE)), A((u32)(s32)(s16)a5));
        t1 = pp_ld_s16(fp + 0xEA);
    }
    v1 = CARMDL(t1);
    if (pp_ld_s8(s0 + 1) != 0) {
        u32 mdl = pp_ld_u32(v1);
        pp_st_u32(fp + 0x6C, v1);
        CV(0x8008B0D8u, "iii", "scene_node_show", 3, A(mdl), A(0), A(MODEL_I(0xC0)));
        v1 = pp_ld_u32(fp + 0x6C);
        pp_st_u8(s0 + 1, 0);
        t1 = pp_ld_s16(fp + 0xEA);
    }
    {
        u32 r = pp_ld_u8(fp + 0xF3), g = pp_ld_u8(fp + 0xF7), b = (u8)a4;
        if (!((s32)r == pp_ld_s8(s0 + 8) && (s32)g == pp_ld_s8(s0 + 9) && (s32)b == pp_ld_s8(s0 + 0xA))) {
            pp_st_u32(fp + 0x68, r);
            pp_st_u32(fp + 0x6C, v1);
            pp_st_u32(fp + 0x60, b);
            pp_st_u32(fp + 0x64, g);
            CV(0x800B10D4u, "iiiii", "sound_bank_unload", 5, A((u32)t1), A(MODEL_I(0x5E)), A(r), A(g), A(b));
            u32 x = pp_ld_u32(fp + 0x68), y = pp_ld_u32(fp + 0x64), z = pp_ld_u32(fp + 0x60);
            v1 = pp_ld_u32(fp + 0x6C);
            t1 = pp_ld_s16(fp + 0xEA);
            pp_st_u8(s0 + 8, (u8)x);
            pp_st_u8(s0 + 9, (u8)y);
            pp_st_u8(s0 + 0xA, (u8)z);
        }
    }
    pp_st_u32(fp + 0x6C, v1);
    pp_st_u8(fp + 0xBB, (u8)a8);
    CV(0x80092FE0u, "ii", "car_parts_color_set", 2, A((u32)t1), A(fp + 0xB8));
    CV(0x8008D6B0u, "ii", "math_utility", 2, A(a7), A(fp + 0xC4));
    {
        s32 sc = pp_ld_s8(0x801613ABu);
        v1 = pp_ld_u32(fp + 0x6C);
        if (sc != 0) {
            f32 f0 = pp_ld_f32(0x801106C0u + ((u32)sc << 2));
            f32 x = pp_ld_f32(fp + 0xC8), y = pp_ld_f32(fp + 0xD4), z = pp_ld_f32(fp + 0xE0);
            pp_st_f32(fp + 0xC8, x * f0);
            pp_st_f32(fp + 0xD4, y * f0);
            pp_st_f32(fp + 0xE0, z * f0);
        }
    }
    pp_st_u32(fp + 0x6C, v1);
    CV(0x8008D6FCu, "iii", "scene_node_pose_set", 3, A((u32)(s32)pp_ld_s16(v1 + 2)), A(a6), A(fp + 0xC4));
    {
        s32 sl = pp_ld_s16(fp + 0xEE);
        s32 tyre = pp_ld_s8(0x80111589u + 13u * (u32)sl + pp_ld_u32(fp + 0x5C));
        v1 = pp_ld_u32(fp + 0x6C);
        if (pp_ld_s32(s0 + 0xC) != tyre) {
            u32 a1t = pp_ld_u32(0x80143F68u + ((u32)tyre << 2) + 0xC);
            pp_st_u32(s0 + 0xC, (u32)tyre);
            s32 v = pp_ld_s8(0x8014978Cu);
            pp_st_u32(fp + 0x6C, v1);
            if (pp_ld_s8(0x80156994u) == 0 && v >= 0 && v < 6)
                CV(0x8008D870u, "iii", "scene_node_tex_set", 3, A((u32)(s32)pp_ld_s16(v1 + 0x1E)), A(pp_ld_u32(0x80143FA8u)), A(0xFFFFFFFFu));
            else
                CV(0x8008D870u, "iii", "scene_node_tex_set", 3, A((u32)(s32)pp_ld_s16(v1 + 0x1E)), A(a1t), A(0xFFFFFFFFu));
            v1 = pp_ld_u32(fp + 0x6C);
        }
        if (pp_ld_s8(0x80156994u) == 0) {
            s32 v = pp_ld_s8(0x8014978Cu);
            if (v >= 0 && v < 6) {
                pp_st_u32(fp + 0x6C, v1);
                CV(0x8008D870u, "iii", "scene_node_tex_set", 3, A((u32)(s32)pp_ld_s16(v1 + 0x1E)), A(pp_ld_u32(0x80143FA8u)), A(0xFFFFFFFFu));
                v1 = pp_ld_u32(fp + 0x6C);
            }
        }
    }
    {
        s32 sl = pp_ld_s16(fp + 0xEE);
        u32 o = 52u * (u32)sl + (pp_ld_u32(fp + 0x5C) << 2);
        f32 f0 = pp_ld_f32(0x80111310u + o);
        if (!(pp_ld_f32(s0 + 0x10) == f0 && pp_ld_f32(s0 + 0x14) == pp_ld_f32(0x80111414u + o))) {
            pp_st_f32(s0 + 0x10, f0);
            f32 f6 = pp_ld_f32(0x80111414u + o);
            u32 c = MODEL_I(0xEA);
            pp_st_u32(fp + 0x6C, v1);
            pp_st_f32(s0 + 0x14, f6);
            CV(0x80390A28u, "ii", "fe_car_wheels", 2, A(c), A((u32)sl));
            v1 = pp_ld_u32(fp + 0x6C);
        }
    }
    {
        u32 v0 = 0x8012E700u + 68u * pp_ld_u32(v1);
        u32 f = pp_ld_u32(v0);
        pp_st_u32(v0 + 4, 0);
        pp_st_u32(v0, f & ~0x10u);
        pp_st_u32(v0, f & ~0x10u & ~0x20u);
    }
}

/* ---- 0x8039ED20 (frame 0x28): tint of player 1's car model --------------
 * flag 1: the word 0x803B3054, else 0x803B3058, into the frame (sp + 0x24 /
 * + 0x20); when the car record (0x80139320 + 64 car, car = s8 0x803B9FD0)
 * has a model (+0 != 0): 0x8008E06C (part, that word) for the model (s16 of
 * +0) and the parts +0x12, +0x16, +0x1E, +0x22, +0x26, +0x2A (the car re-read
 * before each). */
void fe_car_tint(u32 a0)
{
    PP_FRAME_ROM(fp, 0x28);
    u32 s2 = a0 == 1 ? fp + 0x24 : fp + 0x20;
    u32 w = pp_ld_u32(a0 == 1 ? 0x803B3054u : 0x803B3058u);
    u32 v0 = pp_ld_u32(CARMDL(pp_ld_s8(0x803B9FD0u)));
    pp_st_u32(s2, w);
    if (v0 == 0) return;
    static const u8 parts[6] = { 0x12, 0x16, 0x1E, 0x22, 0x26, 0x2A };
    CV(0x8008E06Cu, "ii", "scene_node_color_set", 2, A((u32)(s32)(s16)v0), A(s2));
    for (int k = 0; k < 6; k++)
        CV(0x8008E06Cu, "ii", "scene_node_color_set", 2, A((u32)(s32)pp_ld_s16(CARMDL(pp_ld_s8(0x803B9FD0u)) + parts[k])), A(s2));
}

/* ---- 0x8039E444 (frame 0x90): the stat bars (one player) ----------------
 * player in s6. The 12-byte vector 0x803B303C -> sp + 0x80. Only with fewer
 * than 2 players and not in game mode 2. Confirmed (0x803BA028 [p] == 1) or
 * the cursor row's kind (0x803BA060 [p][0x803B28B8 [p]]) not 1..5: the 11
 * bars 0x803B2618 + 0x23C p (+0 s16 object != -1): 0x8008AE8C (object, 1,
 * 15), 0x800A7AE4 (object, -1); return. Else (car record s3 = 0x80139320 +
 * 64 car + 0x340 p): no header (0x803B25C8 == -1): string 0x803B85CC
 * (0x80092E2C (id, 0, language - 1, 1)) -> 0x800AB70C (str, part +2, 15,
 * -1, 0) -> 0x803B25C8, 0x8008AE8C (it, 1, 15); else its record (0x8012E708
 * + 68 h) = the part (0x8008B3A0 (s16 +2)). u8 0x803B2880 = 0x800BEA30 () x
 * 255; 0x800A61B0 (sp + 0x80, sp + 0x74, part) and the vector x 10 (trunc)
 * -> u8 0x803B2868..6A and 0x803B2890..92. Bars i 0..10 (kind 0x803B2600 [i]
 * 0..4: option tables 0x80111080 % 5 (row kind 3), 0x80111230 % 3 (5),
 * 0x8011103C % 3 (2), 0x8011119C % 4 (4), 0x80110E78 % 2 (1); the row of
 * this kind under the cursor: scale 0x800BEA30 () x f32 0x803B9628 + 1 and
 * colour 1): value changed (+2): its text sprintf (sp + 0x54, 0x803B25EC
 * [kind], v + 1), the old object released (0x80090254), 0x80092E2C,
 * 0x8008E398 (str, +4, -1, 0) -> +0, 0x8008AE8C (+0, 1, 15), offset (0,
 * 1.0 | 2.0 (one view), 15) at +0x28..+0x30, +2 = v. Placement by bar
 * (jump table 0x803B9640): 0, 1, 10: 0x8008B32C (identity, +4, scale),
 * +0x28 / +0x30 = 0, +0x2C = f32 0x803B9628; 2 / 6, 3 / 7, 5 / 9, 4 / 8: the
 * car part s16 +0x1E / +0x22 / +0x26 / +0x2A (0x8008B3A0): 0x8008B32C (part,
 * +4, scale), +0x28..+0x30 = part +0x24..+0x2C, 2 / 6 and 5 / 9 rotated
 * (0x80090E9C (f32 0x803B966C / 0x803B9670, +4)). Then 0x800A7AE4 (object,
 * s16 0x803B25CA), 0x8008B0D8 (object, 0, 1 << p), 0x800A79B8 (object, 1,
 * 0x803B2858 + 40 colour). */
static u32 stat_value(u32 tbl, u32 s6, u32 s7, u32 fpr, s32 want, s32 *s4, f32 *f20, f32 f22, f32 f24)
{
    u32 row = pp_ld_u32(fpr);
    u32 s1 = tbl + 13u * s6;
    if (pp_ld_s32(s7 + (row << 2)) == want) {
        *s4 = 1;
        f32 f0 = pp_call_f(0x800BEA30u, "", "text_scale_get", 0);
        *f20 = f0 * f24 + f22;
    }
    return s1;
}
static void stat_place(u32 s0, u32 s3, s32 part_off, f32 f20, int rot, u32 rot_c)
{
    u32 s1 = s0 + 4;
    u32 v0 = CI(0x8008B3A0u, "i", "scene_node_matrix_get", 1, A((u32)(s32)pp_ld_s16(s3 + (u32)part_off)));
    CV(0x8008B32Cu, "iif", "mat3_scale", 3, A(v0), A(s1), F(f20));
    v0 = CI(0x8008B3A0u, "i", "scene_node_matrix_get", 1, A((u32)(s32)pp_ld_s16(s3 + (u32)part_off)));
    pp_st_f32(s0 + 0x28, pp_ld_f32(v0 + 0x24));
    v0 = CI(0x8008B3A0u, "i", "scene_node_matrix_get", 1, A((u32)(s32)pp_ld_s16(s3 + (u32)part_off)));
    pp_st_f32(s0 + 0x2C, pp_ld_f32(v0 + 0x28));
    v0 = CI(0x8008B3A0u, "i", "scene_node_matrix_get", 1, A((u32)(s32)pp_ld_s16(s3 + (u32)part_off)));
    pp_st_f32(s0 + 0x30, pp_ld_f32(v0 + 0x2C));
    if (rot) CV(0x80090E9Cu, "fi", "mat3_rotate_y", 2, F(pp_ld_f32(rot_c)), A(s1));
}
void fe_car_stats(u32 s6)
{
    PP_FRAME_ROM(fp, 0x90);
    u32 s1 = fp + 0x80;
    pp_st_u32(s1, pp_ld_u32(0x803B303Cu));
    pp_st_u32(s1 + 4, pp_ld_u32(0x803B3040u));
    pp_st_u32(s1 + 8, pp_ld_u32(0x803B3044u));
    if (!(pp_ld_s16(NPL) < 2)) return;
    if (pp_ld_s32(MODE) == 2) return;
    u32 fpr = 0, s7 = 0;
    int show = 0;
    if (pp_ld_s8(0x803BA028u + s6) != 1) {
        fpr = 4u * s6 + 0x803B28B8u;
        s7 = 0x4Cu * s6 + 0x803BA060u;
        s32 kind = pp_ld_s32(s7 + (pp_ld_u32(fpr) << 2));
        show = kind == 1 || kind == 2 || kind == 3 || kind == 4 || kind == 5;
    }
    if (!show) {
        u32 s0 = 0x23Cu * s6 + 0x803B2618u;
        for (u32 k = 0; k != 0x23C; k += 0x34, s0 += 0x34) {
            s32 o = pp_ld_s16(s0);
            if (o == -1) continue;
            CV(0x8008AE8Cu, "iii", "scene_node_hide", 3, A((u32)o), A(1), A(0xF));
            CV(0x800A7AE4u, "ii", "scene_node_reparent", 2, A((u32)(s32)pp_ld_s16(s0)), A(0xFFFFFFFFu));
        }
        return;
    }
    u32 s5 = s6 + 0x803B9FD0u;
    u32 s3 = ((u32)(s32)pp_ld_s8(s5) << 6) + 0x340u * s6 + 0x80139320u;
    if (pp_ld_s32(0x803B25C8u) == -1) {
        s32 lang = (s8)(pp_ld_u8(0x80140BDCu) - 1);
        u32 str = CI(0x80092E2Cu, "iiii", "string_copy_format", 4, A(0x803B85CCu), A(0), A((u32)lang), A(1));
        u32 part = CI(0x8008B3A0u, "i", "scene_node_matrix_get", 1, A((u32)(s32)pp_ld_s16(s3 + 2)));
        u32 h = CI(0x800AB70Cu, "iiiii", "engine_rpm_calc", 5, A(str), A(part), A(0xF), A(0xFFFFFFFFu), A(0));
        pp_st_u32(0x803B25C8u, h);
        CV(0x8008AE8Cu, "iii", "scene_node_hide", 3, A(h), A(1), A(0xF));
    } else {
        u32 part = CI(0x8008B3A0u, "i", "scene_node_matrix_get", 1, A((u32)(s32)pp_ld_s16(s3 + 2)));
        pp_st_u32(0x8012E708u + 68u * pp_ld_u32(0x803B25C8u), part);
    }
    {
        f32 f0 = pp_call_f(0x800BEA30u, "", "text_scale_get", 0);
        pp_st_u8(0x803B2880u, (u8)pp_f2i_u32(f0 * 255.0f));
    }
    {
        u32 part = CI(0x8008B3A0u, "i", "scene_node_matrix_get", 1, A((u32)(s32)pp_ld_s16(s3 + 2)));
        CV(0x800A61B0u, "iii", "mat3_mul_vec3", 3, A(s1), A(fp + 0x74), A(part));
    }
    f32 vx = pp_ld_f32(fp + 0x80) * 10.0f, vy = pp_ld_f32(fp + 0x84) * 10.0f, vz = pp_ld_f32(fp + 0x88) * 10.0f;
    u32 s0 = 0x23Cu * s6 + 0x803B2618u;
    u8 bx = (u8)pp_f2i_s32(vx), by = (u8)pp_f2i_s32(vy), bz = (u8)pp_f2i_s32(vz);
    pp_st_u8(0x803B2868u, bx);
    pp_st_u8(0x803B2869u, by);
    pp_st_u32(fp + 0x8C, 0);
    pp_st_u8(0x803B286Au, bz);
    pp_st_u8(0x803B2890u, bx);
    pp_st_u8(0x803B2891u, by);
    pp_st_u8(0x803B2892u, bz);
    const f32 f30 = 0.0f, f26 = 0.0f, f28 = 15.0f, f22 = 1.0f;
    f32 f24 = pp_ld_f32(0x803B9628u);
    pp_st_u32(fp + 0x30, 0x803B2600u);
    pp_st_u32(fp + 0x28, 1u << (s6 & 31));
    do {
        u32 kp = pp_ld_u32(fp + 0x30);
        s32 s2 = -1, s4 = 0;
        f32 f20 = f22;
        u32 kind = pp_ld_u16(kp);
        u32 sv = 0;
        int md = 0;
        switch (kind < 5 ? kind : 5) {   /* jump table 0x803B962C */
        case 0: sv = stat_value(0x80111080u, s6, s7, fpr, 3, &s4, &f20, f22, f24); md = 5; break;
        case 1: sv = stat_value(0x80111230u, s6, s7, fpr, 5, &s4, &f20, f22, f24); md = 3; break;
        case 2: sv = stat_value(0x8011103Cu, s6, s7, fpr, 2, &s4, &f20, f22, f24); md = 3; break;
        case 3: sv = stat_value(0x8011119Cu, s6, s7, fpr, 4, &s4, &f20, f22, f24); md = 4; break;
        case 4: sv = stat_value(0x80110E78u, s6, s7, fpr, 1, &s4, &f20, f22, f24); md = 2; break;
        default: break;
        }
        if (md) s2 = (s16)pp_rem_s32(pp_ld_s8(sv + (u32)(s32)pp_ld_s8(s5) + 0xD), md);
        if (s2 != pp_ld_s16(s0 + 2)) {
            u32 s1b = s0 + 4;
            CV(0x80004990u, "iii", "libc_sprintf", 3, A(fp + 0x54), A(pp_ld_u32(0x803B25ECu + ((u32)(s32)pp_ld_s16(pp_ld_u32(fp + 0x30)) << 2))), A((u32)(s2 + 1)));
            s32 o = pp_ld_s16(s0);
            if (o != -1) {
                CV(0x80090254u, "i", "scene_node_release_one", 1, A((u32)o));
                pp_st_u16(s0, 0xFFFF);
                pp_st_u16(s0 + 2, 0xFFFF);
            }
            s32 lang = (s8)(pp_ld_u8(0x80140BDCu) - 1);
            u32 str = CI(0x80092E2Cu, "iiii", "string_copy_format", 4, A(fp + 0x54), A(0), A((u32)lang), A(1));
            /* 0x8008E398 returns 0x8008E26C's v0 (registry sig says 'v') */
            u32 obj = CI(0x8008E398u, "iiii", "sign_extend_call", 4, A(str), A(s1b), A(0xFFFFFFFFu), A(0));
            pp_st_u16(s0, (u16)obj);
            CV(0x8008AE8Cu, "iii", "scene_node_hide", 3, A((u32)(s32)pp_ld_s16(s0)), A(1), A(0xF));
            if (pp_ld_s16(VIEWS) == 1) {
                pp_st_f32(s0 + 0x28, f26);
                pp_st_f32(s0 + 0x2C, f22);
                pp_st_f32(s0 + 0x30, f28);
            } else {
                pp_st_f32(s0 + 0x28, f26);
                pp_st_f32(s0 + 0x30, f28);
                pp_st_f32(s0 + 0x2C, 2.0f);
            }
            pp_st_u16(s0 + 2, (u16)s2);
        }
        u32 i = pp_ld_u32(fp + 0x8C);
        switch (i < 11 ? i : 11) {   /* jump table 0x803B9640 */
        case 0: case 1: case 10:
            CV(0x8008B32Cu, "iif", "mat3_scale", 3, A(IDMTX), A(s0 + 4), F(f20));
            pp_st_f32(s0 + 0x28, f30);
            pp_st_f32(s0 + 0x30, f30);
            pp_st_f32(s0 + 0x2C, f24);
            break;
        case 2: case 6: stat_place(s0, s3, 0x1E, f20, 1, 0x803B966Cu); break;
        case 3: case 7: stat_place(s0, s3, 0x22, f20, 0, 0); break;
        case 5: case 9: stat_place(s0, s3, 0x26, f20, 1, 0x803B9670u); break;
        case 4: case 8: stat_place(s0, s3, 0x2A, f20, 0, 0); break;
        default: break;
        }
        CV(0x800A7AE4u, "ii", "scene_node_reparent", 2, A((u32)(s32)pp_ld_s16(s0)), A((u32)(s32)pp_ld_s16(0x803B25CAu)));
        CV(0x8008B0D8u, "iii", "scene_node_show", 3, A((u32)(s32)pp_ld_s16(s0)), A(0), A(pp_ld_u32(fp + 0x28)));
        CV(0x800A79B8u, "iii", "scene_node_fields_1a_1c_set", 3, A((u32)(s32)pp_ld_s16(s0)), A(1), A(0x803B2858u + 40u * (u32)s4));
        u32 ni = pp_ld_u32(fp + 0x8C) + 1;
        pp_st_u32(fp + 0x30, pp_ld_u32(fp + 0x30) + 2);
        pp_st_u32(fp + 0x8C, ni);
        s0 += 0x34;
        if (ni == 11) break;
    } while (1);
}

/* ---- 0x8039EF08 (frame 0xF8): car select, every frame -------------------
 * Per player p, per car-list entry k (0x803B9BC8 + 0x9C p + 12 k, length s16
 * 0x803BA020 [p]): the highlight +0 rises by 5 x dt to 1.0 on the selected
 * entry (s8 0x803B9FD4 [p]), else falls to 0. The heading +4: confirmed
 * (0x803BA028 [p]): the spin settles (10 - frame counter < 2: f32
 * 0x803B9680; else - 0x803B9684, wrapped to (-pi, pi], minus 1 / (9 - frames)
 * of itself, + 0x803B9688); else on a row of kind 11 (the turntable) it eases
 * to 0 (steps 0x803B9694.. x dt x 4 by quadrant, + 0x803B96B8), otherwise it
 * spins (+ 0x803B96BC x dt, wrapped below 2 pi). The entry's matrix (sp +
 * 0xD4): 0x8008B32C (identity, 2.5), 0x80090F44 (0x803B96C0),
 * 0x80090E9C (heading); its position (sp + 0xC0: 0, f32 0x803B96C4..D0 by
 * car % 13 == 10 and one view, 40.5); 0x80390DCC (car, p, colour (battle
 * team colour or the car's colour bytes), s16 0x803B28B0 [p], sp + 0xC0, sp +
 * 0xD4, highlight x 255). With fewer than 3 players (not mode 2) the mirror
 * model in slot 2 (p 0) / 3: car + 0x1A, matrix sp + 0x90 (x 1.2, 0x8009EA68
 * (0x803B96D4)), position x f32 0x803B96D8 (y - 4.0 | 2.5), alpha / 1.5. On
 * the selected entry: the two name-board matrices 0x803B9E40 + 0x60 p
 * (scaled 1.3, rotated by 0x803B96DC / E0 and the heading, offsets by the
 * view count), and in mode 2 the extra slots 1..0x803BA00C: the car of the
 * slot's node (+0 -> +0x28 -> +0 -> +8) when it changed from the shown one
 * (s16 0x803BA018 [k], -1 none: the old model hidden first, alpha 0): its
 * entry's car id = 13 k + car, option bytes 0x801111A9 / 0x80111589, floats
 * 0x80111310 / 0x80111414 = v / 100 + 0.75 from the node's +0xC / +0x12 /
 * +0x14 / +0x15, the model shown (colour +0xF..+0x11, alpha 0xFF). After
 * the list, one player not in mode 2: 0x8039ED20 (player 1 not confirmed
 * and his row kind 1..5), 0x8039E444 (p). */
static void wrap_pi(u32 a, f32 *f0, f32 f20, f32 f22, f32 f24)
{
    while (f22 < *f0) { pp_st_f32(a, *f0 - f20); *f0 = pp_ld_f32(a); }
    while (*f0 <= f24) { pp_st_f32(a, *f0 + f20); *f0 = pp_ld_f32(a); }
}
#define MDL(...) CV(0x80390DCCu, "iiiiiiiii", "fe_car_model", 9, __VA_ARGS__)
void fe_car_frame(void)
{
    PP_FRAME_ROM(fp, 0xF8);
    s32 npl = pp_ld_s16(NPL);
    if (npl <= 0) return;
    s32 p = 0;
    f32 f24 = pp_ld_f32(0x803B9674u), f22 = pp_ld_f32(0x803B9678u);
    const u32 s7 = 0x803B9BC8u;
    f32 f20 = pp_ld_f32(0x803B967Cu);
    pp_st_u32(fp + 0x5C, 0x803BA020u);
    pp_st_u32(fp + 0x60, 0);
    const u32 s5 = fp + 0xC0, s4 = fp + 0xD4;
    do {
        pp_st_u32(fp + 0xD0, 0);
        if (pp_ld_s16(pp_ld_u32(fp + 0x5C)) > 0) {
            pp_st_u32(fp + 0x50, (u32)p + 0x803BA028u);
            pp_st_u32(fp + 0x64, (u32)p + 0x803B9FD4u);
            u32 s3 = s7 + 0x9Cu * (u32)p;
            pp_st_u32(fp + 0x40, pp_ld_u32(fp + 0x60) + 0x803B28B0u);
            pp_st_u32(fp + 0x44, (u32)(s32)(s16)p);
            pp_st_u32(fp + 0x58, 0);
            do {
                /* highlight */
                if (pp_ld_s32(fp + 0xD0) == pp_ld_s8(pp_ld_u32(fp + 0x64))) {
                    pp_st_f32(s3, pp_ld_f32(s3) + 5.0f * pp_ld_f32(DT));
                    if (1.0f < pp_ld_f32(s3)) pp_st_f32(s3, 1.0f);
                } else {
                    pp_st_f32(s3, pp_ld_f32(s3) - 5.0f * pp_ld_f32(DT));
                    if (pp_ld_f32(s3) < 0.0f) pp_st_f32(s3, 0.0f);
                }
                /* heading */
                u32 h = s3 + 4;
                if (pp_ld_s8(pp_ld_u32(fp + 0x50)) != 0) {
                    s32 v0 = 10 - pp_ld_s32(0x803BA030u);
                    if (v0 < 2) pp_st_f32(h, pp_ld_f32(0x803B9680u));
                    else {
                        pp_st_f32(h, pp_ld_f32(h) - pp_ld_f32(0x803B9684u));
                        f32 f6 = (f32)(v0 - 1);
                        f32 f0 = pp_ld_f32(h);
                        wrap_pi(h, &f0, f20, f22, f24);
                        f32 q = f0 / f6;
                        pp_st_f32(h, f0 - q);
                        pp_st_f32(h, pp_ld_f32(h) + pp_ld_f32(0x803B9688u));
                    }
                } else if (pp_ld_s32(0x803BA060u + 0x4Cu * (u32)p + (pp_ld_u32(0x803B28B8u + 4u * (u32)p) << 2)) != 11) {
                    pp_st_f32(h, pp_ld_f32(h) + pp_ld_f32(0x803B96BCu) * pp_ld_f32(DT));
                    f32 f0 = pp_ld_f32(h);
                    if (f20 <= f0) pp_st_f32(h, f0 - f20);
                } else {
                    pp_st_f32(h, pp_ld_f32(h) - pp_ld_f32(0x803B968Cu));
                    f32 f0 = pp_ld_f32(h);
                    wrap_pi(h, &f0, f20, f22, f24);
                    if (pp_ld_f32(0x803B9690u) < f0) {
                        f32 f12 = f22 - f0, f2;
                        if (pp_ld_f32(0x803B9694u) * pp_ld_f32(DT) * 4.0f < f12) f2 = pp_ld_f32(0x803B9698u) * pp_ld_f32(DT) * 4.0f;
                        else f2 = f12;
                        pp_st_f32(h, f0 + f2);
                    } else if (f0 < pp_ld_f32(0x803B969Cu)) {
                        f32 f12 = f0 + f22, f2;
                        if (pp_ld_f32(0x803B96A0u) * pp_ld_f32(DT) * 4.0f < f12) f2 = pp_ld_f32(0x803B96A4u) * pp_ld_f32(DT) * 4.0f;
                        else f2 = f12;
                        pp_st_f32(h, f0 - f2);
                    } else if (0.0f < f0) {
                        f32 f2;
                        if (pp_ld_f32(0x803B96A8u) * pp_ld_f32(DT) * 4.0f < f0) f2 = pp_ld_f32(0x803B96ACu) * pp_ld_f32(DT) * 4.0f;
                        else f2 = f0;
                        pp_st_f32(h, f0 - f2);
                    } else {
                        f32 f12 = -f0, f2;
                        if (pp_ld_f32(0x803B96B0u) * pp_ld_f32(DT) * 4.0f < f12) f2 = pp_ld_f32(0x803B96B4u) * pp_ld_f32(DT) * 4.0f;
                        else f2 = f12;
                        pp_st_f32(h, f0 + f2);
                    }
                    pp_st_f32(h, pp_ld_f32(h) + pp_ld_f32(0x803B96B8u));
                }
                /* the entry's model */
                CV(0x8008B32Cu, "iif", "mat3_scale", 3, A(IDMTX), A(s4), F(2.5f));
                CV(0x80090F44u, "fi", "mat3_rotate_x", 2, F(pp_ld_f32(0x803B96C0u)), A(s4));
                CV(0x80090E9Cu, "fi", "mat3_rotate_y", 2, F(pp_ld_f32(h)), A(s4));
                s32 car = pp_ld_s8(s3 + 9);
                s32 r = pp_rem_s32(car, 13);
                {
                    u32 c = r == 10 ? (pp_ld_s16(VIEWS) == 1 ? 0x803B96C4u : 0x803B96C8u)
                                    : (pp_ld_s16(VIEWS) == 1 ? 0x803B96CCu : 0x803B96D0u);
                    f32 y = pp_ld_f32(c);
                    pp_st_f32(fp + 0xC0, 0.0f);
                    pp_st_f32(fp + 0xC4, y);
                    pp_st_f32(fp + 0xC8, 40.5f);
                }
                u32 s1 = pp_f2i_u32(pp_ld_f32(s3) * 255.0f) & 0xFFu;
                if (pp_ld_s32(MODE) == 6 && pp_ld_s16(0x801164BEu) == 0) {
                    u32 c = pp_ld_u8(0x80138664u + (u32)(s32)pp_ld_s8(0x8012E67Cu + (u32)p));
                    MDL(A((u32)car), A((u32)(s32)pp_ld_s16(fp + 0x46)), A(c), A(c), A(c), A((u32)(s32)pp_ld_s16(pp_ld_u32(fp + 0x40))),
                        A(s5), A(s4), A(s1));
                } else {
                    u32 o = 13u * (u32)p + (u32)r;
                    MDL(A((u32)car), A((u32)(s32)pp_ld_s16(fp + 0x46)), A(pp_ld_u8(0x80111611u + o)), A(pp_ld_u8(0x80111655u + o)),
                        A((u32)(s32)pp_ld_s8(0x80111699u + o)), A((u32)(s32)pp_ld_s16(pp_ld_u32(fp + 0x40))), A(s5), A(s4), A(s1));
                }
                /* the mirror model (fewer than 3 players) */
                if (pp_ld_s16(NPL) < 3 && pp_ld_s32(MODE) != 2) {
                    s32 s0 = p != 0 ? 3 : 2;
                    CV(0x8008B32Cu, "iif", "mat3_scale", 3, A(s4), A(fp + 0x90), F(1.2f));
                    CV(0x8009EA68u, "fi", "mat3_rotate_z", 2, F(pp_ld_f32(0x803B96D4u)), A(fp + 0x90));
                    s32 c2 = pp_ld_s8(s3 + 9);
                    f32 f2 = pp_ld_f32(0x803B96D8u);
                    f32 x = pp_ld_f32(fp + 0xC0), y = pp_ld_f32(fp + 0xC4), z = pp_ld_f32(fp + 0xC8);
                    s32 r2 = pp_rem_s32(c2, 13);
                    pp_st_f32(fp + 0x84, x * f2);
                    f32 f0 = y * f2;
                    pp_st_f32(fp + 0x8C, z * f2);
                    pp_st_f32(fp + 0x88, r2 == 10 ? f0 - 4.0f : f0 - 2.5f);
                    u32 v1 = s7 + 0x9Cu * (u32)s0 + pp_ld_u32(fp + 0x58);
                    pp_st_u8(v1 + 9, (u8)(c2 + 0x1A));
                    f32 fa = (f32)(s32)s1;
                    if ((s32)s1 < 0) fa += 4294967296.0f;
                    if (pp_ld_s32(MODE) == 6 && pp_ld_s16(0x801164BEu) == 0) {
                        u32 c = pp_ld_u8(0x80138664u + (u32)(s32)pp_ld_s8(0x8012E67Cu + (u32)p));
                        u32 al = pp_f2i_u32(fa / 1.5f);
                        MDL(A((u32)(s32)pp_ld_s8(v1 + 9)), A((u32)s0), A(c), A(c), A(c), A((u32)(s32)pp_ld_s16(pp_ld_u32(fp + 0x40))),
                            A(fp + 0x84), A(fp + 0x90), A(al));
                    } else {
                        u32 o = 13u * (u32)p + (u32)pp_rem_s32(pp_ld_s8(s3 + 9), 13);
                        u32 cr = pp_ld_u8(0x80111611u + o), cg = pp_ld_u8(0x80111655u + o);
                        u32 cb = (u32)(s32)pp_ld_s8(0x80111699u + o);
                        u32 al = pp_f2i_u32(fa / 1.5f);
                        MDL(A((u32)(s32)pp_ld_s8(v1 + 9)), A((u32)s0), A(cr), A(cg), A(cb), A((u32)(s32)pp_ld_s16(pp_ld_u32(fp + 0x40))),
                            A(fp + 0x84), A(fp + 0x90), A(al));
                    }
                }
                /* the selected entry: name boards, mode-2 slots */
                if (pp_ld_s32(fp + 0xD0) == pp_ld_s8(pp_ld_u32(fp + 0x64))) {
                    u32 b0 = 0x803B9E40u + 0x60u * (u32)p, b1 = b0 + 0x30;
                    CV(0x8008B32Cu, "iif", "mat3_scale", 3, A(IDMTX), A(b0), F(1.3f));
                    CV(0x8008B32Cu, "iif", "mat3_scale", 3, A(IDMTX), A(b1), F(1.3f));
                    CV(0x80090F44u, "fi", "mat3_rotate_x", 2, F(pp_ld_f32(0x803B96DCu)), A(b0));
                    CV(0x80090F44u, "fi", "mat3_rotate_x", 2, F(pp_ld_f32(0x803B96E0u)), A(b1));
                    CV(0x80090E9Cu, "fi", "mat3_rotate_y", 2, F(pp_ld_f32(s3 + 4)), A(b0));
                    if (pp_ld_s16(VIEWS) == 1) {
                        f32 f2 = pp_ld_f32(0x803B96E4u);
                        pp_st_f32(b0 + 0x24, 0.0f);
                        pp_st_f32(b0 + 0x54, 0.0f);
                        pp_st_f32(b0 + 0x2C, 45.0f);
                        pp_st_f32(b0 + 0x5C, 45.0f);
                        pp_st_f32(b0 + 0x28, f2);
                        pp_st_f32(b0 + 0x58, f2);
                    } else {
                        f32 f0 = pp_ld_f32(0x803B96E8u);
                        pp_st_f32(b0 + 0x24, 0.0f);
                        pp_st_f32(b0 + 0x54, 0.0f);
                        pp_st_f32(b0 + 0x28, f0);
                        pp_st_f32(b0 + 0x58, f0);
                        pp_st_f32(b0 + 0x2C, 45.0f);
                        pp_st_f32(b0 + 0x5C, 45.0f);
                    }
                    if (pp_ld_s32(MODE) == 2 && pp_ld_s8(0x803BA00Cu) + 1 >= 2) {
                        s32 k = 1, lim;
                        u32 s2 = 0x8015269Cu, s1p = 0x803BA01Au;
                        do {
                            u32 t0 = pp_ld_u32(s2);
                            if (t0 == 0 || pp_ld_s16(s1p) != pp_ld_u8(pp_ld_u32(pp_ld_u32(pp_ld_u32(t0) + 0x28)) + 8)) {
                                s32 v = pp_ld_s16(s1p);
                                if (v != -1) {
                                    MDL(A((u32)(s32)pp_ld_s8(s7 + 0x9Cu * (u32)k + 12u * (u32)v + 9)), A((u32)k), A(0), A(0), A(0), A(0),
                                        A(s5), A(s4), A(0));
                                    t0 = pp_ld_u32(s2);
                                }
                            }
                            if (t0 != 0) {
                                u32 v = pp_ld_u8(pp_ld_u32(pp_ld_u32(pp_ld_u32(t0) + 0x28)) + 8);
                                u32 o13 = 13u * (u32)k + v;
                                pp_st_u16(s1p, (u16)v);
                                u32 t1 = s7 + 0x9Cu * (u32)k + 12u * v;
                                pp_st_u8(t1 + 9, (u8)o13);
                                pp_st_u8(0x801111A9u + o13, (u8)pp_ld_s8(pp_ld_u32(pp_ld_u32(pp_ld_u32(t0) + 0x28)) + 0xC));
                                pp_st_u8(0x80111589u + o13, (u8)pp_ld_s8(pp_ld_u32(pp_ld_u32(pp_ld_u32(t0) + 0x28)) + 0x12));
                                u32 o52 = 52u * (u32)k + (v << 2);
                                pp_st_f32(0x80111310u + o52, (f32)pp_ld_s8(pp_ld_u32(pp_ld_u32(pp_ld_u32(t0) + 0x28)) + 0x14) / 100.0f + 0.75f);
                                pp_st_f32(0x80111414u + o52, (f32)pp_ld_s8(pp_ld_u32(pp_ld_u32(pp_ld_u32(t0) + 0x28)) + 0x15) / 100.0f + 0.75f);
                                u32 cn = pp_ld_u32(pp_ld_u32(pp_ld_u32(t0) + 0x28));
                                MDL(A((u32)(s32)pp_ld_s8(t1 + 9)), A((u32)k), A(pp_ld_u8(cn + 0xF)), A(pp_ld_u8(cn + 0x10)),
                                    A((u32)(s32)pp_ld_s8(cn + 0x11)), A(0), A(s5), A(s4), A(0xFF));
                            }
                            lim = pp_ld_s8(0x803BA00Cu) + 1;
                            k++;
                            s2 += 4;
                            s1p += 2;
                        } while (k < lim);
                    }
                }
                {
                    u32 o58 = pp_ld_u32(fp + 0x58);
                    u32 nk = pp_ld_u32(fp + 0xD0) + 1;
                    pp_st_u32(fp + 0xD0, nk);
                    pp_st_u32(fp + 0x58, o58 + 12);
                    s3 += 12;
                }
            } while (pp_ld_s32(fp + 0xD0) < pp_ld_s16(pp_ld_u32(fp + 0x5C)));
            npl = pp_ld_s16(NPL);
        }
        if (npl == 1 && pp_ld_s32(MODE) != 2) {
            u32 a0 = 0;
            if (pp_ld_s8(0x803BA028u) == 0) {
                s32 kind = pp_ld_s32(0x803BA060u + 0x4Cu * (u32)p + (pp_ld_u32(0x803B28B8u + 4u * (u32)p) << 2));
                a0 = kind == 1 || kind == 2 || kind == 3 || kind == 4 || kind == 5;
            }
            CV(0x8039ED20u, "i", "fe_car_tint", 1, A(a0));
            pp_st_u32(fp + 0xCC, (u32)p);
            /* 0x8039E444 takes the player in s6 (oracle IPA map 8039E444=s6) */
            CV(0x8039E444u, "i", "fe_car_stats", 1, A((u32)p));
            f20 = pp_ld_f32(0x803B96ECu);
            f22 = pp_ld_f32(0x803B96F0u);
            f24 = pp_ld_f32(0x803B96F4u);
            npl = pp_ld_s16(NPL);
            p = pp_ld_s32(fp + 0xCC);
        }
        u32 o60 = pp_ld_u32(fp + 0x60), o5c = pp_ld_u32(fp + 0x5C);
        p++;
        pp_st_u32(fp + 0x5C, o5c + 2);
        pp_st_u32(fp + 0x60, o60 + 2);
    } while (p < npl);
}

/* ---- dispatch entries (image A) ------------------------------------------- */
#define RET0 PPRet r; memset(&r, 0, sizeof r)
static PPRet t_frame(const PPArg *a) { RET0; (void)a; fe_car_frame(); return r; }
static PPRet t_model(const PPArg *a)
{
    RET0;
    fe_car_model(a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i, a[4].v.i, a[5].v.i, a[6].v.i, a[7].v.i, a[8].v.i);
    return r;
}
/* 0x80390D2C (frame 0x20; release the sound record of car a0): the 16 records
 * 0x803BA230.. (12 bytes: +0 resource handle, +4 u8 in use, +5 s8 car); the
 * first whose car is (s16)a0: wait until its resource is resident (0x800AC898
 * answers non-zero; a busy-wait in the ROM, time passing through interrupts:
 * the host hook hands hardware time on, as the gfx waits do), release it
 * (0x80096130), 0x800FE4AC (car), +0 = -1, +5 = -1, +4 = 0. The caller's a0
 * is spilled to its home slot (the caller's sp+0). */
extern void (*race_load_spin_hook)(void);
void fe_car_snd_release(s32 a0)
{
    PP_FRAME_ROM(fp, 0x20);
    pp_st_u32(fp + 0x20, (u32)a0);
    s32 car = (s16)a0;
    for (u32 r = 0x803BA230u; r != 0x803BA2F0u; r += 12) {
        if (pp_ld_s8(r + 5) != car) continue;
        if (CI(0x800AC898u, "i", "player_state_get", 1, A(pp_ld_u32(r))) == 0)
            while (CI(0x800AC898u, "i", "player_state_get", 1, A(pp_ld_u32(r))) == 0)
                if (race_load_spin_hook) race_load_spin_hook();
        CV(0x80096130u, "i", "res_slot_release", 1, A(pp_ld_u32(r)));
        CV(0x800FE4ACu, "i", "stat_race_end", 1, A((u32)car));
        pp_st_u32(r, 0xFFFFFFFFu);
        pp_st_u8(r + 5, 0xFF);
        pp_st_u8(r + 4, 0);
        return;
    }
}

static PPRet t_snd(const PPArg *a) { RET0; r.i = (u32)fe_car_snd_alloc(a[0].v.i, a[1].v.i, a[2].v.i); return r; }
static PPRet t_tint(const PPArg *a) { RET0; fe_car_tint(a[0].v.i); return r; }
static PPRet t_stats(const PPArg *a) { RET0; fe_car_stats(a[0].v.i); return r; }
static PPRet t_wheels(const PPArg *a) { RET0; fe_car_wheels(a[0].v.i, a[1].v.i); return r; }
static const PPPortInfo e_frame = { "fe_car_frame", 0x8039EF08u, "", 'v', 32, t_frame, 'A' };
static const PPPortInfo e_model = { "fe_car_model", 0x80390DCCu, "iiiiiiiii", 'v', 32, t_model, 'A' };
static const PPPortInfo e_snd = { "fe_car_snd_alloc", 0x80390BC0u, "iii", 'i', 32, t_snd, 'A' };
static const PPPortInfo e_tint = { "fe_car_tint", 0x8039ED20u, "i", 'v', 32, t_tint, 'A' };
static const PPPortInfo e_stats = { "fe_car_stats", 0x8039E444u, "i", 'v', 32, t_stats, 'A' };
static PPRet t_sndrel(const PPArg *a) { RET0; fe_car_snd_release((s32)a[0].v.i); return r; }
static const PPPortInfo e_sndrel = { "fe_car_snd_release", 0x80390D2Cu, "i", 'v', 32, t_sndrel, 'A' };
static const PPPortInfo e_wheels = { "fe_car_wheels", 0x80390A28u, "ii", 'v', 32, t_wheels, 'A' };
/* 0x80390D2C (fe_car_snd_release) is registered (docs/082 item 2). It used to be held back because the render walk
 * faulted after a car change; the cause was not this function: 0x800AF5E0 (the node allocator wrapper the car-model
 * builder 0x800B15B4 calls) returned nothing in its generated port, so the car's node handles 0x80139320 + 64 car were 0
 * and the release path's 0x80090228 (CARMDL+2, 1) freed node 0 instead of the car's node, leaving the car's nodes
 * linked to the released model directory. Fixed by game/save/save_slot_valid.c (returns v0).
 * fe10_carfns2_pending[] is kept, empty, for any future held-back entry. */
const PPPortInfo *const fe10_carfns2_entries[] = { &e_frame, &e_model, &e_snd, &e_tint, &e_stats, &e_wheels, &e_sndrel, NULL };
const PPPortInfo *const fe10_carfns2_pending[] = { NULL };
