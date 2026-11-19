/*
 * scene_mtx_instance — builds a fixed-point Mtx from an instance record's rotation and position.
 *
 * Arguments: view index, the instance record (3x3 float rotation at +0,
 * position at +36), the output Mtx, a w value and an "absolute" flag. The
 * position is taken relative to the view's camera position unless absolute is
 * set. Returns 0 without writing when any component of the position is
 * outside +-2048. Otherwise writes the rotation scaled by 65536, the position
 * scaled by 2^20 and w scaled by 65536 into the Mtx and returns 1.
 *
 * ROM: 0x8009D45C (684 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/gu_types.h"
#include "native/nat_bounds.h"
#include "native/nat_thunk.h"

/* the first 48 bytes of an instance record: its 3x3 rotation (N64 +0) and its position (+36) */
typedef struct SceneInstance {
    f32 m[9];
    f32 pos[3];
} SceneInstance;

s32 pp_scene_mtx_instance(s32 idx, const SceneInstance *src, GuMtx *out, f32 w, s32 absolute);

/* the two words of one matrix entry pair: integer halves in w[row], fraction halves in w[row + 8] */
static void mtx_put(GuMtx *o, s32 word, s32 a, s32 b)
{
    o->w[word] = ((u32)a & 4294901760u) | ((u32)b >> 16);
    o->w[word + 8] = ((u32)a << 16) | ((u32)b & 65535);
}

s32 pp_scene_mtx_instance(s32 idx, const SceneInstance *src, GuMtx *out, f32 w, s32 absolute)
{
    f32 x;
    f32 y;
    f32 z;
    f32 sc;
    s32 a;
    s32 b;
    s32 c;
    s32 d;

    if (absolute != 0) {
        x = src->pos[0];
        y = src->pos[1];
        z = src->pos[2];
    } else {
        const View *v = &NAT_AT(views, idx);

        x = src->pos[0] - v->pos_24[0];
        y = src->pos[1] - v->pos_24[1];
        z = src->pos[2] - v->pos_24[2];
    }
    if (x <= -2048.0f || x >= 2048.0f)
        return 0;
    if (y <= -2048.0f || y >= 2048.0f)
        return 0;
    if (z <= -2048.0f || z >= 2048.0f)
        return 0;
    a = pp_f2i_s32(x * 1048576.0f);
    b = pp_f2i_s32(y * 1048576.0f);
    c = pp_f2i_s32(z * 1048576.0f);
    d = pp_f2i_s32(w * 65536.0f);
    mtx_put(out, 6, a, b);
    mtx_put(out, 7, c, d);
    sc = 65536.0f;
    a = pp_f2i_s32(src->m[0] * sc);
    b = pp_f2i_s32(src->m[1] * sc);
    mtx_put(out, 0, a, b);
    a = pp_f2i_s32(src->m[2] * sc);
    mtx_put(out, 1, a, 0);
    a = pp_f2i_s32(src->m[3] * sc);
    b = pp_f2i_s32(src->m[4] * sc);
    mtx_put(out, 2, a, b);
    a = pp_f2i_s32(src->m[5] * sc);
    mtx_put(out, 3, a, 0);
    a = pp_f2i_s32(src->m[6] * sc);
    b = pp_f2i_s32(src->m[7] * sc);
    mtx_put(out, 4, a, b);
    a = pp_f2i_s32(src->m[8] * sc);
    mtx_put(out, 5, a, 0);
    return 1;
}

PPRet pp_thunk_scene_mtx_instance(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    SceneInstance src;
    GuMtx out;
    s32 i, ok;

    for (i = 0; i < 9; i++)
        src.m[i] = nt_rdf(a[1].v.i + 4 * i);
    for (i = 0; i < 3; i++)
        src.pos[i] = nt_rdf(a[1].v.i + 36 + 4 * i);
    for (i = 0; i < 16; i++)
        out.w[i] = nt_rd32(a[2].v.i + 4 * i);
    ok = pp_scene_mtx_instance((s32)a[0].v.i, &src, &out, a[3].v.f, (s32)a[4].v.i);
    for (i = 0; i < 16; i++)
        nt_wr32(a[2].v.i + 4 * i, out.w[i]);
    r.i = (u32)ok;
    return r;
}
const PPPortInfo pp_info_scene_mtx_instance = { "scene_mtx_instance", 0x8009D45Cu, "iiifi", 'i', 32, pp_thunk_scene_mtx_instance, 'g' };
