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

s32 pp_scene_mtx_instance(s32 idx, u32 src, u32 out, f32 w, s32 absolute);

s32 pp_scene_mtx_instance(s32 idx, u32 src, u32 out, f32 w, s32 absolute)
{
    {
        f32 x;
        f32 y;
        f32 z;
        f32 sc;
        s32 a;
        s32 b;
        s32 c;
        s32 d;
        u32 o = out;
        if (absolute != 0)
            {
                x = pp_ld_f32(src + 36 /*.pos*/ + 0 * 4u);
                y = pp_ld_f32(src + 36 /*.pos*/ + 1 * 4u);
                z = pp_ld_f32(src + 36 /*.pos*/ + 2 * 4u);
            }
        else
            {
                x = pp_ld_f32(src + 36 /*.pos*/ + 0 * 4u) - pp_ld_f32(0x80150B70u + (u32)idx * 152u + 36 /*.pos*/ + 0 * 4u);
                y = pp_ld_f32(src + 36 /*.pos*/ + 1 * 4u) - pp_ld_f32(0x80150B70u + (u32)idx * 152u + 36 /*.pos*/ + 1 * 4u);
                z = pp_ld_f32(src + 36 /*.pos*/ + 2 * 4u) - pp_ld_f32(0x80150B70u + (u32)idx * 152u + 36 /*.pos*/ + 2 * 4u);
            }
        if (x <= -2048.0f || x >= 2048.0f)
            {
                return 0;
            }
        if (y <= -2048.0f || y >= 2048.0f)
            {
                return 0;
            }
        if (z <= -2048.0f || z >= 2048.0f)
            {
                return 0;
            }
        a = pp_f2i_s32(x * 1048576.0f);
        b = pp_f2i_s32(y * 1048576.0f);
        c = pp_f2i_s32(z * 1048576.0f);
        d = pp_f2i_s32(w * 65536.0f);
        pp_st_u32(o + 6 * 4u, ((u32)a & 4294901760u) | ((u32)b >> 16));
        pp_st_u32(o + 14 * 4u, ((u32)a << 16) | ((u32)b & 65535));
        pp_st_u32(o + 7 * 4u, ((u32)c & 4294901760u) | ((u32)d >> 16));
        pp_st_u32(o + 15 * 4u, ((u32)c << 16) | ((u32)d & 65535));
        sc = 65536.0f;
        a = pp_f2i_s32(pp_ld_f32(src + 0 /*.m*/ + 0 * 4u) * sc);
        b = pp_f2i_s32(pp_ld_f32(src + 0 /*.m*/ + 1 * 4u) * sc);
        pp_st_u32(o + 0 * 4u, ((u32)a & 4294901760u) | ((u32)b >> 16));
        pp_st_u32(o + 8 * 4u, ((u32)a << 16) | ((u32)b & 65535));
        a = pp_f2i_s32(pp_ld_f32(src + 0 /*.m*/ + 2 * 4u) * sc);
        pp_st_u32(o + 1 * 4u, ((u32)a & 4294901760u) | ((u32)0 >> 16));
        pp_st_u32(o + 9 * 4u, ((u32)a << 16) | (0 & (u32)65535));
        a = pp_f2i_s32(pp_ld_f32(src + 0 /*.m*/ + 3 * 4u) * sc);
        b = pp_f2i_s32(pp_ld_f32(src + 0 /*.m*/ + 4 * 4u) * sc);
        pp_st_u32(o + 2 * 4u, ((u32)a & 4294901760u) | ((u32)b >> 16));
        pp_st_u32(o + 10 * 4u, ((u32)a << 16) | ((u32)b & 65535));
        a = pp_f2i_s32(pp_ld_f32(src + 0 /*.m*/ + 5 * 4u) * sc);
        pp_st_u32(o + 3 * 4u, ((u32)a & 4294901760u) | ((u32)0 >> 16));
        pp_st_u32(o + 11 * 4u, ((u32)a << 16) | (0 & (u32)65535));
        a = pp_f2i_s32(pp_ld_f32(src + 0 /*.m*/ + 6 * 4u) * sc);
        b = pp_f2i_s32(pp_ld_f32(src + 0 /*.m*/ + 7 * 4u) * sc);
        pp_st_u32(o + 4 * 4u, ((u32)a & 4294901760u) | ((u32)b >> 16));
        pp_st_u32(o + 12 * 4u, ((u32)a << 16) | ((u32)b & 65535));
        a = pp_f2i_s32(pp_ld_f32(src + 0 /*.m*/ + 8 * 4u) * sc);
        pp_st_u32(o + 5 * 4u, ((u32)a & 4294901760u) | ((u32)0 >> 16));
        pp_st_u32(o + 13 * 4u, ((u32)a << 16) | (0 & (u32)65535));
        return 1;
    }
}

PPRet pp_thunk_scene_mtx_instance(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_scene_mtx_instance((s32)a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.f, (s32)a[4].v.i);
    return r;
}
const PPPortInfo pp_info_scene_mtx_instance = { "scene_mtx_instance", 0x8009D45Cu, "iiifi", 'i', 32, pp_thunk_scene_mtx_instance, 'g' };
