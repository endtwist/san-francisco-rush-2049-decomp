/*
 * phys_wheel_pre_pass — car-vs-track collision pre-pass of phase A.
 *
 * Takes the car. The four wheels' world positions (car+0x274) pick distinct cells
 * of the collision grid; the face lists of those cells are decoded, and each face
 * that is not already the pending one, not a wall (0x2000), not type 15 and not
 * marked 0x4000 is tested with face_contact (against a contact record initialised
 * from the template at 0x801174DC) and marked. A pending contact is then applied
 * (phys_contact_apply). Finally the marks are cleared, and for each wall face every
 * wheel's movement since the previous tick (car+0x2A4) is tested against it
 * (0x800C3AD0, 0x800AD128); a wheel that crossed into the wall
 * produces a contact that is applied. At the end the previous positions
 * (car+0x2A4, 12 floats) are overwritten with the current ones.
 * 250, -5 and 1 are ROM immediates.
 *
 * ROM: 0x800C6404 (1468 bytes)
 */
#include "physics/physai.h"

#define HIT_TEMPLATE  0x801174DCu
#define WHEEL_ORDER   0x801174C4u
#define FACE_LISTS    0x80152460u
#define FACES         0x801497F8u

static f32 rom_floor(f32 f)
{
    if (f < 0.0f && (f32)pp_f2i_s32(f) != f)
        return f - 1.0f;
    return f;
}

void phys_wheel_pre_pass(u32 car)
{
    PP_FRAME(fp, 392);
    const u32 hit = fp + 0, cslot = fp + 48, list = fp + 52, slots = fp + 336, cells = fp + 344;
    const u32 v360 = fp + 360, v372 = fp + 372, f384 = fp + 384, u388 = fp + 388;
    pp_copy(hit, HIT_TEMPLATE, 48u);
    s32 n = 0;
    for (s32 i = 0; i < 4; i++) {
        u32 wp = car + 0x274 + 12 * (u32)i;
        f32 x = rom_floor(LDF(wp + 0));
        f32 z = rom_floor(LDF(wp + 8));
        u32 cell = pp_call_i(0x800ACA9Cu, "iiii", "grid_cell", 4, pp_ai(LDUW(car + 0x3A0 + 4 * (u32)i)),
                             pp_ai((u32)(s32)(s16)pp_f2i_s32(x)), pp_ai((u32)(s32)(s16)pp_f2i_s32(z)), pp_ai(cslot));
        if (cell == 0)
            continue;
        s32 fresh = 1;
        for (s32 j = n - 1; j >= 0; j--) {
            if (cell == LDUW(cells + 4 * (u32)j) && LDH(cslot) == LDH(slots + 2 * (u32)j)) {
                fresh = 0;
                break;
            }
        }
        if (fresh) {
            STH(slots + 2 * (u32)n, LDH(cslot));
            pp_st_u32(cells + 4 * (u32)n, cell);
            n++;
        }
    }
    s32 cnt = 0;
    for (s32 k = 0; k < n; k++) {
        u32 cell = LDUW(cells + 4 * (u32)k);
        s32 slot = LDH(slots + 2 * (u32)k);
        s32 t = LDUH(cell + 12 + 2 * (u32)slot);
        if ((16 << (slot & 31)) & LDUB(cell + 3))
            t |= 0x10000;
        if (t == 0)
            continue;
        u32 src = LDUW(FACE_LISTS) + (u32)t;
        s32 end = LDUB(src);
        pp_call_v(0x800ADCE0u, "iiii", "trk_polylist_decode", 4, pp_ai(src + 1), pp_ai((u32)end), pp_ai(list + 2 * (u32)cnt), pp_ai(0));
        end = end + cnt;
        for (s32 j = cnt; j < end; j++) {
            u32 face = LDUW(FACES) + (u32)LDUH(list + 2 * (u32)j) * 24u;
            if (LDUW(hit + 0) == face)
                continue;
            s32 fl = LDUH(face);
            if (!(fl & 0x4000) && !(fl & 0x2000) && (fl & 15) != 15) {
                pp_call_v(0x800C5644u, "iii", "face_contact", 3, pp_ai(car), pp_ai(face), pp_ai(hit));
                pp_st_u16(face, (u16)(LDUH(face) | 0x4000));
            }
        }
        cnt = end;
    }
    if (LDUW(hit + 0) != 0)
        pp_call_v(0x800C36A0u, "ii", "phys_contact_apply", 2, pp_ai(car), pp_ai(hit));
    for (s32 k = 0; k < cnt; k++) {
        u32 face = LDUW(FACES) + (u32)LDUH(list + 2 * (u32)k) * 24u;
        pp_st_u16(face, (u16)(LDUH(face) & 0xBFFF));
        if (!(LDUH(face) & 0x2000))
            continue;
        for (s32 j = 0; j != 4; j++) {
            u32 wv = car + 12 * (u32)(s32)LDB(WHEEL_ORDER + (u32)j);
            STF(f384, 250.0f);
            if ((s16)pp_call_i(0x800C3AD0u, "iiiiiiif", "trk_poly_test", 8, pp_ai(face), pp_ai(wv + 0x274),
                               pp_ai(wv + 0x2A4), pp_ai(v360), pp_ai(f384), pp_ai(u388), pp_ai(hit + 4), pp_af(-5.0f)) == 0)
                continue;
            pp_call_v(0x800AD128u, "iiiiif", "trk_road_tube", 6, pp_ai(face), pp_ai(LDUH(u388)),
                      pp_ai(car + 12 * (u32)j + 0x274), pp_ai(v360), pp_ai(hit + 4), pp_af(0.0f));
            STF(f384, LDF(v360 + 4));
            if (LDF(v360 + 4) < -5.0f || 0.0f <= LDF(v360 + 4))
                continue;
            wv = car + 12 * (u32)(s32)LDB(WHEEL_ORDER + (u32)j);
            for (u32 c = 0; c < 3; c++) STF(v360 + 4 * c, LDF(wv + 0x274 + 4 * c) - LDF(wv + 0x2A4 + 4 * c));
            pp_call_v(0x800A61B0u, "iii", "mat3_mul_vec3", 3, pp_ai(v360), pp_ai(v372), pp_ai(hit + 4));
            if (0.0f <= LDF(v372 + 4))
                continue;
            pp_st_u32(hit + 0, face);
            STH(hit + 40, (s16)j);
            STH(hit + 42, (s16)j);
            STF(hit + 44, -LDF(f384));
            pp_call_v(0x800C36A0u, "ii", "phys_contact_apply", 2, pp_ai(car), pp_ai(hit));
        }
    }
    for (u32 i = 0; i < 12; i++) STF(car + 0x2A4 + 4 * i, LDF(car + 0x274 + 4 * i));
}
