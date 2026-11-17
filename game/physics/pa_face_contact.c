/*
 * phys_face_contact — tests a car's body box against one collision face and records the deepest contact.
 *
 * Takes the car, a 24-byte collision face and the 48-byte contact record "hit"
 * that the wall pre-pass shares between faces. Vertex 0 of the face is the origin
 * of face space. The four body corners (car+0x274) are taken into face space; a
 * second set, pushed along the car's up axis (by -3 for face types 5 and 6, else
 * -4.5 or -0.5 depending on how upright the face is against the car), completes an
 * 8-corner box. Each of the 8 box edges (table at 0x801174CC) that crosses the face plane is
 * clipped against the face outline, and the deepest one whose moving corner heads
 * into the face wins.
 * Faces of type 4, 7 and 3 are triggers instead of surfaces (armed only when the
 * car's race record has +0x358 and +0x359 clear and car+0x6C4 is -1): type 4 sets
 * car+0x640 (and in game modes 4 and 6 calls 0x803914B4); type 7 sets car+0x6CD and
 * starts a respawn; type 3 does the same, plays sound 21 for a local player when
 * sound is on, and returns at its first clipped edge.
 * A winning contact is stored in hit when hit is empty. Otherwise the shallower of
 * the two is applied (phys_contact_apply) and the function calls itself for the
 * other, so at most one face stays pending.
 * The stack frame mirrors the ROM's, so the callees (which run at the ROM's sp)
 * see the same stack contents.
 *
 * ROM: 0x800C5644 (3520 bytes)
 */
#include "physics/physai.h"

#define FC_IDX_BASE   0x80152568u  /* u32: base of the packed vertex-index lists */
#define FC_VERTS      0x8015201Cu  /* u32: vertex table (8 bytes per vertex) */
#define FC_CORNER     0x801174C4u  /* s8[4]: corner order */
#define FC_EDGES      0x801174CCu  /* s8[16]: box edges (ka at [e], kb at [e+8]) */
#define FC_UP_DOT_MIN 0x80123F8Cu  /* f32 .rodata */
#define FC_RECS       0x80152818u  /* per-slot race records, 952 bytes */
#define FC_MODE       0x8014A110u
#define FC_KIND       0x80153E8Fu  /* u8, 8 bytes per slot */
#define FC_SOUND_ON   0x8010FFC0u

static f32 vtx_x(u32 v) { return (f32)((LDH(v + 0) * 32) + ((LDUH(v + 6) & 0x7C00) >> 10)) * 0.03125f; }
static f32 vtx_y(u32 v) { return (f32)((LDH(v + 2) * 32) + ((LDUH(v + 6) & 0x3E0) >> 5)) * 0.03125f; }
static f32 vtx_z(u32 v) { return (f32)((LDH(v + 4) * 32) + (LDUH(v + 6) & 0x1F)) * 0.03125f; }

/* trigger gate of types 3/4/7: record +0x359, +0x358 and car+0x6C4 */
static s32 trigger_armed(u32 car, s32 slot)
{
    u32 rec = FC_RECS + (u32)slot * 952u;
    return LDB(rec + 857) == 0 && LDB(rec + 856) == 0 && LDH(car + 1732) == -1;
}

void phys_face_contact(u32 car, u32 face, u32 hit)
{
    PP_FRAME_ROM(sp, 608);
    const u32 idx = sp + 568, org = sp + 552, d = sp + 540, pts = sp + 444, pv = sp + 316, mtx = sp + 280;
    STW(sp + 276, 0);                                   /* conv */
    u32 n = LDUH(face + 2) & 15u;
    pp_call_i(0x800AD5D0u, "iii", "trk_vidx_decode", 3, pp_ai(LDUW(FC_IDX_BASE) + LDUH(face + 22)), pp_ai(n), pp_ai(idx));
    u32 v = LDUW(FC_VERTS) + (u32)LDUH(idx) * 8u;
    STF(org + 0, vtx_x(v));
    STF(org + 4, vtx_y(v));
    STF(org + 8, vtx_z(v));
    pp_call_v(0x800AD650u, "ii", "trk_poly_mat", 2, pp_ai(face + 4), pp_ai(mtx));
    for (u32 i = 0; i < 4; i++) {
        u32 c = car + (u32)(LDB(FC_CORNER + i) * 12);
        STF(d + 0, LDF(c + 628) - LDF(org + 0));
        STF(d + 4, LDF(c + 632) - LDF(org + 4));
        STF(d + 8, LDF(c + 636) - LDF(org + 8));
        pp_call_v(0x800A61B0u, "iii", "mat3_mul_vec3", 3, pp_ai(d), pp_ai(pts + 12 * i), pp_ai(mtx));
    }
    s32 type = LDUH(face) & 15;
    f32 scale;
    if (type == 5 || type == 6) {
        scale = -3.0f;
    } else {
        f32 dot = LDF(car + 768) * LDF(mtx + 20) + (LDF(mtx + 12) * LDF(car + 760) + LDF(mtx + 16) * LDF(car + 764));
        scale = dot < RO_F32(FC_UP_DOT_MIN) ? -4.5f : -0.5f;
        STF(sp + 236, scale);
    }
    pp_call_v(0x800A61B0u, "iii", "mat3_mul_vec3", 3, pp_ai(car + 760), pp_ai(d), pp_ai(mtx));
    {
        f32 sx = LDF(d + 0) * scale, sy = LDF(d + 4) * scale, sz = LDF(d + 8) * scale;
        for (u32 i = 0; i < 4; i++) {
            STF(pts + 48 + 12 * i + 0, sx + LDF(pts + 12 * i + 0));
            STF(pts + 48 + 12 * i + 4, sy + LDF(pts + 12 * i + 4));
            STF(pts + 48 + 12 * i + 8, sz + LDF(pts + 12 * i + 8));
        }
    }
    STF(sp + 256, 0.0f);                                /* best */
    STW(sp + 220, -1);                                  /* bestk */
    for (s32 e = 0; e < 8; e++) {
        s32 ka = LDB(FC_EDGES + (u32)e), kb = LDB(FC_EDGES + 8 + (u32)e);
        u32 p0 = pts + (u32)(ka * 12), p1 = pts + (u32)(kb * 12);
        f32 y0 = LDF(p0 + 4), y1 = LDF(p1 + 4);
        if (!(y0 * y1 < 0.0f))
            continue;
        if (LDW(sp + 276) == 0) {
            STW(sp + 276, 1);
            u32 vt = LDUW(FC_VERTS);
            for (s32 j = (s32)n - 1; j > 0; j--) {
                u32 w = vt + (u32)LDUH(idx + 2 * (u32)j) * 8u;
                STF(pv + 8 * (u32)j + 0, vtx_x(w));
                STF(pv + 8 * (u32)j + 4, vtx_z(w));
            }
        }
        f32 x0 = LDF(p0 + 0), z0 = LDF(p0 + 8);
        f32 dx = LDF(p1 + 0) - x0, dz = LDF(p1 + 8) - z0;
        if (y1 == y0)
            continue;
        f32 dy = y1 - y0;
        STF(sp + 240, dx);
        f32 px = LDF(pv + 8);
        f32 u = y0 / dy;
        STF(sp + 252, y0);
        STF(sp + 248, y1);
        STF(sp + 236, dz);
        u = __builtin_fabsf(u);
        STF(sp + 204, x0 + dx * u);
        STF(sp + 200, z0 + dz * u);
        f32 t;
        if (0.0f < dy) {
            t = u;
            STF(sp + 240, -LDF(sp + 240));
            STF(sp + 236, -LDF(sp + 236));
        } else {
            t = 1.0f - u;
        }
        STF(sp + 148, dy);
        f32 hz = LDF(sp + 200);
        if (0.0f < -px * hz)
            continue;
        f32 pz = 0.0f;
        dz = LDF(sp + 236);
        if (!(dz == 0.0f)) {
            f32 q = -hz / dz;
            if (0.0f < q && q < t)
                t = q;
        }
        if (n >= 3) {
            s32 outside = 0;
            for (u32 k = 2; k < n; k++) {
                f32 vx = LDF(pv + 8 * k + 0), vz = LDF(pv + 8 * k + 4);
                f32 ex = vx - px, ez = vz - pz;
                f32 c1 = ex * (LDF(sp + 200) - pz);
                f32 c2 = (LDF(sp + 204) - px) * ez;
                if (c1 < c2) { outside = 1; break; }
                f32 a = ex * LDF(sp + 236), b = ez * LDF(sp + 240);
                if (!(b == a)) {
                    f32 q = (c2 - c1) / (a - b);
                    if (0.0f < q && q < t)
                        t = q;
                }
                px = vx;
                pz = vz;
            }
            if (outside)
                continue;
        }
        {
            f32 c1 = pz * LDF(sp + 204), c2 = px * LDF(sp + 200);
            if (c1 < c2)
                continue;
            f32 a = px * LDF(sp + 236);
            type = LDUH(face) & 15;
            f32 b = pz * LDF(sp + 240);
            if (!(b == a)) {
                f32 q = (c1 - c2) / (a - b);
                if (0.0f < q && q < t)
                    t = q;
            }
        }
        if (type == 4) {
            s32 slot = LDH(car + 1990);
            if (trigger_armed(car, slot)) {
                s32 mode = LDW(FC_MODE);
                if (mode == 6 || mode == 4) {
                    STW(sp + 272, ka);
                    STW(sp + 268, kb);
                    pp_call_v(0x803914B4u, "iiii", "battle_hit_event", 4, pp_ai((u32)(s32)(s8)slot),
                              pp_ai((u32)(s32)(s8)slot), pp_ai((u32)-1), pp_ai((u32)(s32)(s8)slot));
                }
                STB(car + 1600, 1);
            }
        } else if (type == 7) {
            s32 slot = LDH(car + 1990);
            if (trigger_armed(car, slot)) {
                STB(car + 1741, 1);
                STW(sp + 268, kb);
                STW(sp + 272, ka);
                pp_call_v(0x800C54F0u, "ii", "car_respawn_start", 2, pp_ai((u32)slot), pp_ai(1));
            }
        } else if (type == 3) {
            s32 slot = LDH(car + 1990);
            if (!trigger_armed(car, slot))
                return;
            STB(car + 1741, 1);
            pp_call_v(0x800C54F0u, "ii", "car_respawn_start", 2, pp_ai((u32)slot), pp_ai(1));
            if (LDUB(FC_KIND + (u32)(LDH(car + 1990) * 8)) != 6)
                return;
            if (LDB(FC_SOUND_ON) == 0)
                return;
            pp_call_i(0x80092360u, "iiii", "snd_play", 4, pp_ai(21), pp_ai(0), pp_ai(1), pp_ai(2));
            return;
        }
        t = t * LDF(sp + 148);
        if (t < 0.0f)
            t = -t;
        if (!(LDF(sp + 256) < t))
            continue;
        s32 k = -LDF(sp + 252) / LDF(sp + 248) < 1.0f ? ka : kb;
        u32 c = car + (u32)(LDB(FC_CORNER + (u32)k) * 12);
        STF(org + 0, LDF(c + 628) - LDF(c + 676));
        STF(org + 4, LDF(c + 632) - LDF(c + 680));
        STF(org + 8, LDF(c + 636) - LDF(c + 684));
        STW(sp + 264, k);
        pp_call_v(0x800A61B0u, "iii", "mat3_mul_vec3", 3, pp_ai(org), pp_ai(d), pp_ai(mtx));
        if (0.0f <= LDF(d + 4))
            continue;
        STF(sp + 256, t);
        STW(sp + 216, e);
        STW(sp + 220, k);
    }
    if (LDW(sp + 220) < 0)
        return;
    u32 old = LDUW(hit);
    if (old == 0) {
        pp_st_u32(hit, face);
        pp_call_v(0x8008D6B0u, "ii", "mat3_copy", 2, pp_ai(mtx), pp_ai(hit + 4));
        STH(hit + 40, (s16)LDW(sp + 220));
        STH(hit + 42, (s16)LDW(sp + 216));
        STF(hit + 44, LDF(sp + 256));
        return;
    }
    if (LDF(hit + 44) < LDF(sp + 256)) {
        pp_call_v(0x800C36A0u, "ii", "phys_contact_apply", 2, pp_ai(car), pp_ai(hit));
        pp_st_u32(hit, 0);
        pp_call_v(0x800C5644u, "iii", "face_contact", 3, pp_ai(car), pp_ai(face), pp_ai(hit));
        return;
    }
    pp_st_u32(hit, face);
    pp_call_v(0x8008D6B0u, "ii", "mat3_copy", 2, pp_ai(mtx), pp_ai(hit + 4));
    STH(hit + 40, (s16)LDW(sp + 220));
    STH(hit + 42, (s16)LDW(sp + 216));
    STF(hit + 44, LDF(sp + 256));
    STW(sp + 188, old);
    pp_call_v(0x800C36A0u, "ii", "phys_contact_apply", 2, pp_ai(car), pp_ai(hit));
    pp_st_u32(hit, 0);
    pp_call_v(0x800C5644u, "iii", "face_contact", 3, pp_ai(car), pp_ai(LDUW(sp + 188)), pp_ai(hit));
}
