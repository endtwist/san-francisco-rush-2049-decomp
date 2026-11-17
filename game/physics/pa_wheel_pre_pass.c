/* game/physics/pa_wheel_pre_pass.c — 0x800C6404 (1468 bytes): car-vs-
 * track collision pre-pass of phase A (docs/067). Was "wheel_pre_pass" (a
 * GC_STUB); the wave-2 port carries the misattributed name camera_victory.
 *
 * Local frame (shadow stack, 392 bytes):
 *   hit  +0   48-byte contact record, initialised from the template at
 *             0x801174DC (data in the mirror): +0 face, +4 basis[9],
 *             +40/+42 s16 wheel, +44 depth
 *   +48  s16 cell slot written by 0x800ACA9C;  +52 u16 face list
 *   +336 s16 slot[4]; +344 u32 cell[4]; +360/+372 vec3; +384 f32; +388 u16
 *
 *  1. wheel i = 0..3: x, z = floor(world pos car+0x274+12i .x/.z) (ROM inline
 *     floor: trunc, minus 1 for non-integral negatives); cell =
 *     0x800ACA9C(grid car+0x3A0[i], (s16)x, (s16)z, &slot); keep distinct
 *     (cell, slot) pairs.
 *  2. per cell: t = u16 cell+12[slot] | (0x10 << slot & u8 cell+3 ? 0x10000 : 0);
 *     t != 0: src = [0x80152460] + t, n = *src; 0x800ADCE0(src+1, n, &list[cnt], 0)
 *     appends n face indices; face = [0x801497F8] + 24*idx; a face other than
 *     hit.face, without flags 0x4000/0x2000 and type (flags & 15) != 15:
 *     0x800C5644(car, face, &hit) and flags |= 0x4000.
 *  3. hit.face != 0 -> 0x800C36A0(car, &hit).
 *  4. every listed face: flags &= ~0x4000; if flags & 0x2000 (wall), each
 *     wheel j (index table s8 0x801174C4[j]): 250 -> +384;
 *     0x800C3AD0(face, pos_w, prev_w car+0x2A4+12w, &v360, &f384, &u388, hit.basis, -5)
 *     != 0: 0x800AD128(face, u388, pos_j, &v360, hit.basis, 0); f384 = v360.y;
 *     if -5 <= v360.y < 0: v360 = pos_w - prev_w; 0x800A61B0(v360 -> v372, hit.basis);
 *     v372.y < 0: hit = {face, wheel j, j, depth -f384}; 0x800C36A0(car, &hit).
 *  5. previous positions car+0x2A4[12 floats] = world positions car+0x274.
 * 250, -5, 1 are ROM immediates; tables and the template come from the mirror. */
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
