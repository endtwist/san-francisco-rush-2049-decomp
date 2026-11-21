/*
 * track_render — scene-node visibility and level-of-detail decisions of the track renderer.
 *
 * trk_node_chain_visible (0x8009DC50) and trk_node_visible (0x8009DD18) tell
 * whether a node and its children and siblings are not hidden in viewport vp
 * (flag bit 0x100 << vp). trk_scenery_cull_mirror sets or clears the
 * scenery bit of every scene node from the camera position, on the RDRAM mirror
 * (the converted routine is game/track/trk_scenery_cull.c; this copy serves the
 * tools that read RDRAM dumps until the switch). trk_node_lod_select
 * (front half of 0x8009C8F0, depth-0 case) picks the model level and distance
 * for a node. The remaining helpers build the matrix words and range tests for
 * the viewport's eye-relative position.
 *
 * ROM: 0x8009DC50  trk_node_chain_visible
 * ROM: 0x8009DD18  trk_node_visible
 * ROM: 0x8009C8F0  trk_node_lod_select
 * ROM: 0x8009D99C  render helper
 */
#include "track_render.h"
#include <math.h>
#include <stdio.h>

/* ---- 0x8009DC50 ---------------------------------------------------------- */
s32 trk_node_chain_visible(u32 node, s32 vp)
{
    u32 bit = 0x100u << vp;
    for (;;) {
        if (!(trk_r32(node) & bit)) return 1;
        s16 child = trk_rs16(node + 0x16);
        if (child >= 0 && trk_node_chain_visible(TRK_NODES + (u32)child * TRK_NODE_STRIDE, vp))
            return 1;
        s16 next = trk_rs16(node + 0x18);
        if (next < 0) return 0;
        node = TRK_NODES + (u32)next * TRK_NODE_STRIDE;
    }
}

/* ---- 0x8009DD18 ---------------------------------------------------------- */
s32 trk_node_visible(u32 node, s32 vp)
{
    if (!(trk_r32(node) & (0x100u << vp))) return 1;
    s16 child = trk_rs16(node + 0x16);
    if (child < 0) return 0;
    return trk_node_chain_visible(TRK_NODES + (u32)child * TRK_NODE_STRIDE, vp) ? 1 : 0;
}

/* ---- 0x8009EBC0 on the mirror ---------------------------------------------- */
/* jump table 0x80123B14[track] -> case code; each case loads one mask-table
 * base (case address -> base, read off the disassembly 0x8009EDB4..EF78). */
static const struct { u32 code, base; } k_mask_case[19] = {
    {0x8009EDB4, 0x8011B898}, {0x8009EDCC, 0x8011BFE8}, {0x8009EDE4, 0x8011C738},
    {0x8009EDFC, 0x8011CE88}, {0x8009EE14, 0x8011D618}, {0x8009EE2C, 0x8011DC88},
    {0x8009EE44, 0x8011E428}, {0x8009EE5C, 0x8011E438}, {0x8009EE74, 0x8011E448},
    {0x8009EE8C, 0x8011E458}, {0x8009EEA4, 0x8011E468}, {0x8009EEBC, 0x8011E548},
    {0x8009EED4, 0x8011E558}, {0x8009EEEC, 0x8011E568}, {0x8009EF04, 0x8011E578},
    {0x8009EF1C, 0x8011E588}, {0x8009EF34, 0x8011E598}, {0x8009EF4C, 0x8011E5A8},
    {0x8009EF64, 0x8011E5B8},
};

s32 trk_scenery_cull_mirror(s32 vp, const f32 pos[3], s32 force_all)
{
    (void)vp;
    u32 base = trk_r32(TRK_SCENE_BOXES);
    s32 best = -1, counter = 0;
    f32 best_score = 0.0f;
    if (base == 0) return -1;
    u32 box = base;
    for (;;) {
        f32 dx = pos[0] - trk_rf(box + 0x34);
        f32 dy = pos[1] - trk_rf(box + 0x38);
        f32 dz = pos[2] - trk_rf(box + 0x3C);
        if (trk_rf(box + 0x50) <= dx && dx <= trk_rf(box + 0x5C) &&
            trk_rf(box + 0x54) <= dy &&
            trk_rf(box + 0x58) <= dz && dz <= trk_rf(box + 0x64)) {
            f32 h = sqrtf(dz * dz + dx * dx);
            f32 score = h;
            if (trk_rf(box + 0x60) * 0.75f < dy) score = h + (dy - trk_rf(box + 0x54));
            if (best < 0 || score < best_score) { best = counter; best_score = score; }
        }
        s16 next = trk_rs16(box + 0x44);
        if (next < 0) break;
        counter++;
        box = base + (u32)next * 0x68;
    }

    s8 track = (s8)trk_r8(TRK_TRACK_INDEX);
    u32 mask;
    if (best < 0) {
        mask = 0x8011E75C;
    } else {
        if ((u32)(s32)track >= 19) {
            fprintf(stderr, "STUB: trk_scenery_cull_mirror track %d >= 19 (ROM reads an uninitialised stack slot)\n", track);
            return best;
        }
        u32 code = trk_r32(TRK_SCENERY_JT + (u32)track * 4);
        mask = 0;
        for (int i = 0; i < 19; i++) if (k_mask_case[i].code == code) mask = k_mask_case[i].base;
        if (!mask) { fprintf(stderr, "track_render: unknown scenery jump-table target %08X\n", code); return best; }
        mask += (u32)best * 16;
    }
    s32 count = trk_r8(TRK_SCENERY_CNT + (u32)(s32)track);
    if (count <= 0) return best;
    u32 node = TRK_NODES + (u32)(s32)trk_rs16(TRK_SCENERY_FIRST) * TRK_NODE_STRIDE;
    u32 bit = 1, word = mask;
    for (s32 i = 0; i < count; i++, node += TRK_NODE_STRIDE) {
        if (i != 0 && (i & 0x1F) == 0) { word += 4; bit = 1; }
        u32 m = trk_r32(word);
        u32 fl = trk_r32(node);
        if (((m & bit) || force_all) && trk_r8(TRK_SCENERY_OFF) == 0) fl &= 0x7FFFFFFFu;
        else fl |= 0x80000000u;
        trk_w32(node, fl);
        bit <<= 1;
    }
    return best;
}

/* ---- 0x8009C8F0 front half (LOD / distance cull), depth-0 case ---------- */
u32 trk_node_lod_select(u32 node, s32 vp, s32 *level_out, f32 *dist_out)
{
    u16 id = trk_r16(node + 0x14);
    u32 flags = trk_r32(node);
    u32 model = trk_r32(TRK_MODEL_TABS + (u32)(id >> 10) * 8) + (u32)(id & 0x3FF) * 0x58;
    s32 s1 = trk_rs16(model + 0x16) - 1;
    u32 vpbit = 0x100u << vp;
    f32 d = trk_rf(0x80124EE8);                /* ROM global: last distance */

    if (flags & 4) {
        s1 = (s32)(flags & 3);
        d = s1 == 0 ? 0.0f : trk_rf(model + (u32)s1 * 16 + 0xC);
        trk_wf(0x80124EE8, d);
    } else {
        f32 cut = trk_rf(model + (u32)s1 * 16 + 0x1C);
        int measure = cut == 0.0f || (flags & vpbit) ? (flags & 8) != 0 : 1;
        if (measure) {
            u32 obj = trk_r32(node + 8);
            u32 cam = TRK_CAMERAS + (u32)vp * TRK_CAMERA_STRIDE;
            f32 x = trk_rf(obj + 0x24) - trk_rf(cam + 0x24);
            f32 y = trk_rf(obj + 0x28) - trk_rf(cam + 0x28);
            f32 z = trk_rf(obj + 0x2C) - trk_rf(cam + 0x2C);
            d = sqrtf((x * x + y * y) + z * z);
            trk_wf(0x80124EE8, d);
        }
    }
    if (dist_out) *dist_out = d;
    if (flags & vpbit) return 0;
    u32 s6 = model + (u32)s1 * 16;
    f32 cut = trk_rf(s6 + 0x1C);
    if (cut != 0.0f && cut * trk_rf(node + 0xC) < d) return 0;
    if (flags & 4) {
        s32 n = trk_rs16(model + 0x16);
        if (!(s1 < n)) s1 = n - 1;
        s6 = model + (u32)s1 * 16;
    } else if (s1 > 0) {
        f32 sc = trk_rf(node + 0xC);
        while (d < trk_rf(s6 + 0xC) * sc) {
            s1--;
            s6 -= 16;
            if (s1 == 0) break;
        }
    }
    if (level_out) *level_out = s1;
    return trk_r32(s6 + 0x20);
}

/* ---- s15.16 matrix packing used by all three builders ------------------- */
static void mtx_put(u8 out[64], int word, s32 a, s32 b)
{
    u32 hi = ((u32)a & 0xFFFF0000u) | ((u32)b >> 16);
    u32 lo = ((u32)a << 16) | ((u32)b & 0xFFFFu);
    u8 *p = out + word * 4, *q = out + 0x20 + word * 4;
    p[0] = (u8)(hi >> 24); p[1] = (u8)(hi >> 16); p[2] = (u8)(hi >> 8); p[3] = (u8)hi;
    q[0] = (u8)(lo >> 24); q[1] = (u8)(lo >> 16); q[2] = (u8)(lo >> 8); q[3] = (u8)lo;
}

static int out_of_range(f32 x, f32 y, f32 z)
{
    const f32 lo = -2048.0f, hi = 2048.0f;     /* lui 0xC500 / 0x4500 */
    if (x <= lo || hi <= x) return 1;
    if (y <= lo || hi <= y) return 1;
    if (z <= lo || hi <= z) return 1;
    return 0;
}

static void eye_rel(s32 vp, u32 p, f32 *x, f32 *y, f32 *z)
{
    u32 cam = TRK_CAMERAS + (u32)vp * TRK_CAMERA_STRIDE;
    *x = trk_rf(p + 0) - trk_rf(cam + 0x24);
    *y = trk_rf(p + 4) - trk_rf(cam + 0x28);
    *z = trk_rf(p + 8) - trk_rf(cam + 0x2C);
}

/* ---- 0x8009D99C ---------------------------------------------------------- */
s32 trk_mtx_axes(s32 vp, u32 R, u32 pos, u8 out[64], f32 scale, s32 rel)
{
    f32 x, y, z;
    if (rel) { x = trk_rf(pos); y = trk_rf(pos + 4); z = trk_rf(pos + 8); }
    else eye_rel(vp, pos, &x, &y, &z);
    if (out_of_range(x, y, z)) return 0;
    const f32 k16 = 1048576.0f, k1 = 65536.0f;   /* lui 0x4980 / 0x4780 */
    mtx_put(out, 6, (s32)(x * k16), (s32)(y * k16));
    mtx_put(out, 7, (s32)(z * k16), (s32)(scale * k1));
    mtx_put(out, 0, (s32)(trk_rf(R + 0x00) * k1), (s32)(trk_rf(R + 0x10) * k1));
    mtx_put(out, 1, (s32)(trk_rf(R + 0x20) * k1), 0);
    mtx_put(out, 2, (s32)(trk_rf(R + 0x04) * k1), (s32)(trk_rf(R + 0x14) * k1));
    mtx_put(out, 3, (s32)(trk_rf(R + 0x24) * k1), 0);
    mtx_put(out, 4, (s32)(trk_rf(R + 0x08) * k1), (s32)(trk_rf(R + 0x18) * k1));
    mtx_put(out, 5, (s32)(trk_rf(R + 0x28) * k1), 0);
    return 1;
}

/* ---- 0x8009D45C ---------------------------------------------------------- */
s32 trk_mtx_instance(s32 vp, u32 obj, u8 out[64], f32 scale, s32 rel)
{
    f32 x, y, z;
    if (rel) { x = trk_rf(obj + 0x24); y = trk_rf(obj + 0x28); z = trk_rf(obj + 0x2C); }
    else eye_rel(vp, obj + 0x24, &x, &y, &z);
    if (out_of_range(x, y, z)) return 0;
    const f32 k16 = 1048576.0f, k1 = 65536.0f;
    mtx_put(out, 6, (s32)(x * k16), (s32)(y * k16));
    mtx_put(out, 7, (s32)(z * k16), (s32)(scale * k1));
    for (int r = 0; r < 3; r++) {
        mtx_put(out, r * 2, (s32)(trk_rf(obj + r * 12 + 0) * k1), (s32)(trk_rf(obj + r * 12 + 4) * k1));
        mtx_put(out, r * 2 + 1, (s32)(trk_rf(obj + r * 12 + 8) * k1), 0);
    }
    return 1;
}

/* ---- 0x8009D708 ---------------------------------------------------------- */
void trk_mtx_far(s32 vp, u32 obj, u8 out[64], f32 scale, s32 rel)
{
    f32 x, y, z, k;
    if (rel) { x = trk_rf(obj + 0x24); y = trk_rf(obj + 0x28); z = trk_rf(obj + 0x2C); }
    else eye_rel(vp, obj + 0x24, &x, &y, &z);
    f32 d = sqrtf((x * x + y * y) + z * z);
    if (1600.0f < d) {                         /* lui 0x44C8 */
        k = 1600.0f / d;
        x = x * k; y = y * k; z = z * k;
    } else k = 1.0f;
    const f32 k16 = 1048576.0f, k1 = 65536.0f;
    mtx_put(out, 6, (s32)(x * k16), (s32)(y * k16));
    mtx_put(out, 7, (s32)(z * k16), (s32)(scale * k1));
    k = k * k1;
    for (int r = 0; r < 3; r++) {
        mtx_put(out, r * 2, (s32)(trk_rf(obj + r * 12 + 0) * k), (s32)(trk_rf(obj + r * 12 + 4) * k));
        mtx_put(out, r * 2 + 1, (s32)(trk_rf(obj + r * 12 + 8) * k), 0);
    }
}

/* ---- walker excerpt: matrix path per node -------------------------------- */
s32 trk_node_matrix(u32 node, s32 vp, u8 out[64], s32 rel)
{
    u32 flags = trk_r32(node);
    if (flags & 0x80) return -1;
    u32 obj = trk_r32(node + 8);
    for (int k = 0; k < 3; k++) trk_wf(0x80124F78 + 4 * k, trk_rf(obj + 0x24 + 4 * k));
    f32 scale10 = trk_rf(node + 0x10);
    if (flags & 0x10000) {
        f32 s = trk_rf(node + 0xC);
        if (s == 1.0f) return trk_mtx_axes(vp, 0x80124EF0, obj + 0x24, out, scale10, rel);
        for (u32 r = 0; r < 3; r++)
            for (u32 c = 0; c < 3; c++)
                trk_wf(0x801403D8 + r * 16 + c * 4, trk_rf(0x80124EF0 + r * 16 + c * 4) * trk_rf(node + 0xC));
        for (u32 i = 0; i < 3; i++) {
            trk_wf(0x801403D8 + 0x30 + i * 4, trk_rf(0x80124EF0 + 0x30 + i * 4));
            trk_wf(0x801403D8 + i * 16 + 0xC, trk_rf(0x80124EF0 + i * 16 + 0xC));
        }
        return trk_mtx_axes(vp, 0x801403D8, obj + 0x24, out, scale10, rel);
    }
    if (flags & 0x8000) return trk_mtx_axes(vp, 0x80124F30, obj + 0x24, out, scale10, rel);
    if (flags & 0x400000) { trk_mtx_far(vp, obj, out, scale10, rel); return 1; }
    return trk_mtx_instance(vp, obj, out, scale10, rel);
}
