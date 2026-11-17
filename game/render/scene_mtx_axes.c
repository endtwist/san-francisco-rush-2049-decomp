/*
 * scene_mtx_axes — builds a fixed-point N64 Mtx from a float basis matrix and a position.
 *
 * Arguments: view index, a 4x4 float matrix whose first three columns give
 * the axes, a position (vec3), the output Mtx, a w value and an "absolute"
 * flag. The position is taken relative to the view's camera position
 * (0x80150B70 + 152*view + 36) unless absolute is set. Returns 0 without
 * writing when any component of the position is outside +-2048. Otherwise it
 * writes the 3x3 axes scaled by 65536, the position scaled by 2^20 and w
 * scaled by 65536 into the Mtx (integer halves in words 0-7, fraction halves
 * in words 8-15) and returns 1.
 *
 * ROM: 0x8009D99C (692 bytes)
 */
#include "pp_rt.h"

s32 pp_scene_mtx_axes(s32 idx, u32 m, u32 pos, u32 out, f32 w, s32 absolute);

s32 pp_scene_mtx_axes(s32 idx, u32 m, u32 pos, u32 out, f32 w, s32 absolute)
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
                x = pp_ld_f32(pos + 0 * 4u);
                y = pp_ld_f32(pos + 1 * 4u);
                z = pp_ld_f32(pos + 2 * 4u);
            }
        else
            {
                x = pp_ld_f32(pos + 0 * 4u) - pp_ld_f32(0x80150B70u + (u32)idx * 152u + 36 /*.pos*/ + 0 * 4u);
                y = pp_ld_f32(pos + 1 * 4u) - pp_ld_f32(0x80150B70u + (u32)idx * 152u + 36 /*.pos*/ + 1 * 4u);
                z = pp_ld_f32(pos + 2 * 4u) - pp_ld_f32(0x80150B70u + (u32)idx * 152u + 36 /*.pos*/ + 2 * 4u);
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
        a = pp_f2i_s32(pp_ld_f32(m + 0 * 16u + 0 * 4u) * sc);
        b = pp_f2i_s32(pp_ld_f32(m + 1 * 16u + 0 * 4u) * sc);
        pp_st_u32(o + 0 * 4u, ((u32)a & 4294901760u) | ((u32)b >> 16));
        pp_st_u32(o + 8 * 4u, ((u32)a << 16) | ((u32)b & 65535));
        a = pp_f2i_s32(pp_ld_f32(m + 2 * 16u + 0 * 4u) * sc);
        pp_st_u32(o + 1 * 4u, ((u32)a & 4294901760u) | ((u32)0 >> 16));
        pp_st_u32(o + 9 * 4u, ((u32)a << 16) | (0 & (u32)65535));
        a = pp_f2i_s32(pp_ld_f32(m + 0 * 16u + 1 * 4u) * sc);
        b = pp_f2i_s32(pp_ld_f32(m + 1 * 16u + 1 * 4u) * sc);
        pp_st_u32(o + 2 * 4u, ((u32)a & 4294901760u) | ((u32)b >> 16));
        pp_st_u32(o + 10 * 4u, ((u32)a << 16) | ((u32)b & 65535));
        a = pp_f2i_s32(pp_ld_f32(m + 2 * 16u + 1 * 4u) * sc);
        pp_st_u32(o + 3 * 4u, ((u32)a & 4294901760u) | ((u32)0 >> 16));
        pp_st_u32(o + 11 * 4u, ((u32)a << 16) | (0 & (u32)65535));
        a = pp_f2i_s32(pp_ld_f32(m + 0 * 16u + 2 * 4u) * sc);
        b = pp_f2i_s32(pp_ld_f32(m + 1 * 16u + 2 * 4u) * sc);
        pp_st_u32(o + 4 * 4u, ((u32)a & 4294901760u) | ((u32)b >> 16));
        pp_st_u32(o + 12 * 4u, ((u32)a << 16) | ((u32)b & 65535));
        a = pp_f2i_s32(pp_ld_f32(m + 2 * 16u + 2 * 4u) * sc);
        pp_st_u32(o + 5 * 4u, ((u32)a & 4294901760u) | ((u32)0 >> 16));
        pp_st_u32(o + 13 * 4u, ((u32)a << 16) | (0 & (u32)65535));
        return 1;
    }
}

PPRet pp_thunk_scene_mtx_axes(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_scene_mtx_axes((s32)a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i, a[4].v.f, (s32)a[5].v.i);
    return r;
}
const PPPortInfo pp_info_scene_mtx_axes = { "scene_mtx_axes", 0x8009D99Cu, "iiiifi", 'i', 32, pp_thunk_scene_mtx_axes, 'g' };
