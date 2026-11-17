/*
 * phys_wheel_force — finds the road under one wheel and fills its contact state.
 *
 * Called four times by phase A. Takes the car, the wheel's world position, an output
 * point, an output road code, an output basis and the wheel number. The position's x
 * and z (floored the way the ROM does) select a cell of the collision grid
 * (per-wheel cache at car+0x3A0), which gives a list of face indices. Each face whose
 * type (flags & 15) is not 5, 6 or 15 is tested with 0x800C3AD0; the nearest hit
 * deeper than -5 (250 as the start depth) provides the road point, basis and the
 * face hint at car+0x5A0. Wall faces (0x2000) and path faces (0x1000) are refined
 * with 0x800AD128 and 0x800ACC18. The face fills the road code (type), the
 * visual code (+0x61C), the slope (+0x624, negated by flag 0x8000) and the surface
 * attribute (+0x62C). Faces of type 3, 4 and 7 under 0.25 are triggers handled as
 * in face_contact (water, respawn, respawn with sound). With no face, the code and
 * attributes are 0, the point is the wheel position 200 units down and the basis
 * is the identity at 0x8011418C.
 * The frame mirrors the ROM's: the face list sits in the frame with locals above it,
 * so a list longer than 36 entries overwrites them, and the code re-reads them
 * from memory where the ROM does. The hazard branch calls 0x803914B4 and 0x80092360,
 * as the ROM does.
 *
 * ROM: 0x800C6AA0 (1564 bytes)
 */
#include "physics/physai.h"

static f32 rom_floor(f32 f)
{
    if (f < 0.0f && (f32)pp_f2i_s32(f) != f)
        return f - 1.0f;
    return f;
}

void phys_wheel_force(u32 car_in, u32 pos_in, u32 out, u32 code_in, u32 basis_in, s32 wheel_in)
{
    PP_FRAME(fp, 0x148);
    const u32 list = fp + 0xB4, pt = fp + 0xFC, dep = fp + 0x10C, cslot = fp + 0x116, bidx = fp + 0x118;
    const u32 idxp = fp + 0x11A, ctr = fp + 0x120, b2 = fp + 0x124;
    const u32 s_car = fp + 0x148, s_pos = fp + 0x14C, s_out = fp + 0x150, s_code = fp + 0x154;
    const u32 s_basis = fp + 0x158, s_wheel = fp + 0x15C;
    STW(s_basis, (s32)basis_in);     /* the caller's argument words (already there from a ROM caller) */
    STW(s_wheel, wheel_in);
    STW(s_car, (s32)car_in);
    STW(s_code, (s32)code_in);
    u32 best = 0;                    /* sp+0xA4 */
    f32 b = 250.0f;
    f32 x = rom_floor(LDF(pos_in + 0));
    f32 z = rom_floor(LDF(pos_in + 8));
    u32 car = LDUW(s_car);
    u32 c4 = car + 4 * (u32)LDW(s_wheel);           /* t0 (sp+0x74): car + 4*wheel */
    STW(s_pos, (s32)pos_in);
    u32 cell = pp_call_i(0x800ACA9Cu, "iiii", "grid_cell", 4, pp_ai(LDUW(c4 + 0x3A0)),
                         pp_ai((u32)(s32)(s16)pp_f2i_s32(x)), pp_ai((u32)(s32)(s16)pp_f2i_s32(z)), pp_ai(cslot));
    u32 c2;                                          /* sp+0x70: car + 2*wheel, for the per-wheel u16 fields */
    if (cell == 0) {
        c2 = LDUW(s_car) + 2 * (u32)LDW(s_wheel);
        goto miss;
    }
    pp_st_u32(c4 + 0x3A0, cell);
    u32 t = LDUH(cell + 12 + 2 * (u32)(s32)LDH(cslot));
    if (LDUB(cell + 3) & (16u << (LDH(cslot) & 31)))
        t |= 0x10000u;
    if (t == 0) {
        c2 = LDUW(s_car) + 2 * (u32)LDW(s_wheel);
        goto miss;
    }
    u32 src = LDUW(0x80152460u) + t;
    c2 = LDUW(s_car) + 2 * (u32)LDW(s_wheel);
    u32 n = LDUB(src);
    pp_call_v(0x800ADCE0u, "iiii", "trk_polylist_decode", 4, pp_ai(src + 1), pp_ai(n), pp_ai(list), pp_ai(LDUH(c2 + 0x5A0)));
    for (u32 i = 0; i < n; i++) {
        u32 face = LDUW(0x801497F8u) + (u32)LDUH(list + 2 * i) * 24u;
        u32 ty = LDUH(face) & 15;
        if (ty == 5 || ty == 6 || ty == 15)
            continue;
        STF(dep, b);
        STW(ctr, (s32)i);
        STW(s_out, (s32)out);
        s16 hit = (s16)pp_call_i(0x800C3AD0u, "iiiiiiif", "trk_poly_test", 8, pp_ai(face), pp_ai(LDUW(s_pos)), pp_ai(0),
                                 pp_ai(pt), pp_ai(dep), pp_ai(idxp), pp_ai(b2), pp_af(-5.0f));
        i = (u32)LDW(ctr);           /* the ROM reloads the counter and out from the frame */
        out = LDUW(s_out);
        if (hit == 0)
            continue;
        if (-5.0f < LDF(dep) && LDF(dep) < b) {
            best = face;
            STH(bidx, (s16)LDUH(idxp));
            STF(out + 0, LDF(pt + 0));
            b = LDF(dep);
            STF(out + 4, LDF(pt + 4));
            STF(out + 8, LDF(pt + 8));
            STW(ctr, (s32)i);
            pp_call_v(0x8008D6B0u, "ii", "mat3_copy", 2, pp_ai(b2), pp_ai(LDUW(s_basis)));
            i = (u32)LDW(ctr);
            pp_st_u16(c2 + 0x5A0, LDUH(list + 2 * i));
        }
    }
    if (b == 250.0f) {
        c2 = LDUW(s_car) + 2 * (u32)LDW(s_wheel);
        goto miss;
    }
    car = LDUW(s_car);
    if (LDF(out + 4) < 1.0f && (LDUH(best + 2) & 0x30))
        pp_st_u32(car + 0x648, best);
    car = LDUW(s_car);
    if (LDUH(best) & 0x2000) {
        pp_call_v(0x800AD128u, "iiiiif", "trk_road_tube", 6, pp_ai(best), pp_ai(LDUH(bidx)), pp_ai(LDUW(s_pos)), pp_ai(out),
                  pp_ai(LDUW(s_basis)), pp_af(250.0f));
        car = LDUW(s_car);
        if (LDF(out + 4) < -5.0f)
            goto miss;
    } else if (LDUH(best) & 0x1000) {
        pp_call_v(0x800ACC18u, "iiiii", "fPathInterp", 5, pp_ai(best), pp_ai(LDUH(bidx)), pp_ai(LDUW(s_pos)), pp_ai(out),
                  pp_ai(LDUW(s_basis)));
        car = LDUW(s_car);
    }
    u32 code = LDUW(s_code);
    STW(code, LDUH(best) & 15);
    STH(c2 + 0x61C, (s16)((LDUH(best) & 0xF0) >> 4));
    STH(c2 + 0x624, (s16)((LDUH(best) & 0xF00) >> 8));
    if (LDUH(best) & 0x8000)
        STH(c2 + 0x624, (s16)-LDH(c2 + 0x624));
    pp_st_u16(c2 + 0x62C, LDUH(best + 2));
    if (LDUH(best + 2) & 0x30)
        pp_st_u16(c2 + 0x62C, (u16)(LDUH(best + 2) & 0x7FF));
    {
        s32 s = LDW(code);
        if ((s == 3 || s == 4 || s == 7) && LDF(out + 4) < 0.25f) {
            s16 slot = LDH(car + 0x7C6);
            u32 rec = PA_RECS + (u32)(s32)slot * PA_REC_STRIDE;
            if (LDB(rec + 0x359) != 0 || LDB(rec + 0x358) != 0 || LDH(car + 0x6C4) != -1)
                return;
            if (s == 4) {
                s32 mode = LDW(0x8014A110u);
                if (mode == 6 || mode == 4) {
                    pp_call_v(0x803914B4u, "iii", "battle_splash", 3, pp_ai((u32)(s32)(s8)slot), pp_ai((u32)(s32)(s8)slot),
                              pp_ai((u32)-1));
                    car = LDUW(s_car);
                }
                STB(car + 0x640, 1);
            } else if (s == 7) {
                STB(car + 0x6CD, 1);
                pp_call_v(0x800C54F0u, "ii", "car_respawn_start", 2, pp_ai((u32)(s32)slot), pp_ai(1));
            } else {
                STB(car + 0x6CD, 1);
                pp_call_v(0x800C54F0u, "ii", "car_respawn_start", 2, pp_ai((u32)(s32)slot), pp_ai(1));
                if (LDB(0x8010FFC0u) != 0)
                    pp_call_v(0x80092360u, "iiii", "snd_play", 4, pp_ai(0x15), pp_ai(0), pp_ai(1), pp_ai(2));
            }
        }
    }
    return;
miss:
    {
        u32 code = LDUW(s_code), pos = LDUW(s_pos);
        STW(code, 0);
        STH(c2 + 0x61C, 0);
        STH(c2 + 0x624, 0);
        pp_st_u16(c2 + 0x62C, 0);
        STF(out + 0, LDF(pos + 0));
        STF(out + 4, LDF(pos + 4) - -200.0f);
        STF(out + 8, LDF(pos + 8));
        pp_call_v(0x8008D6B0u, "ii", "mat3_copy", 2, pp_ai(0x8011418Cu), pp_ai(LDUW(s_basis)));
    }
}
