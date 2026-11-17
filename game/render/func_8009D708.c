/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8009D708
 *   ROM addr : 0x8009D708   size: 660 bytes   image: game (0x80086A50)
 *   subsystem: track
 *   source   : SFRush2049-decomp/src/blob/func_8009D708.c (byte-matched; lock src/blob/func_8009D708.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/render/func_8009D708.c (see docs/058). */
#include "pp_rt.h"

void pp_func_8009D708(s32 idx, u32 obj, u32 m, f32 scale, s32 absolute);

/* func_8009D708 @ 0x8009D708: mechanically ported by port.py */
void pp_func_8009D708(s32 idx, u32 obj, u32 m, f32 scale, s32 absolute)
{
    {
        f32 x;
        f32 y;
        f32 z;
        f32 s;
        s32 a;
        s32 b;
        s32 xi;
        s32 yi;
        s32 zi;
        s32 wi;
        if (absolute)
            {
                x = pp_ld_f32(obj + 36 /*.pos*/ + 0 * 4u);
                y = pp_ld_f32(obj + 36 /*.pos*/ + 1 * 4u);
                z = pp_ld_f32(obj + 36 /*.pos*/ + 2 * 4u);
            }
        else
            {
                x = pp_ld_f32(obj + 36 /*.pos*/ + 0 * 4u) - pp_ld_f32(0x80150B70u + (u32)idx * 152u + 36 /*.pos*/ + 0 * 4u);
                y = pp_ld_f32(obj + 36 /*.pos*/ + 1 * 4u) - pp_ld_f32(0x80150B70u + (u32)idx * 152u + 36 /*.pos*/ + 1 * 4u);
                z = pp_ld_f32(obj + 36 /*.pos*/ + 2 * 4u) - pp_ld_f32(0x80150B70u + (u32)idx * 152u + 36 /*.pos*/ + 2 * 4u);
            }
        s = sqrtf((x * x + y * y) + z * z);
        if (s > 1.6e3f)
            {
                s = 1.6e3f / s;
                x = x * s;
                y = y * s;
                z = z * s;
            }
        else
            {
                s = 1.0f;
            }
        xi = pp_f2i_s32(x * 1048576.0f);
        yi = pp_f2i_s32(y * 1048576.0f);
        zi = pp_f2i_s32(z * 1048576.0f);
        pp_st_u32(m + 6 * 4u, ((u32)xi & 4294901760u) | ((u32)yi >> 16));
        pp_st_u32(m + 14 * 4u, (u32)((xi << 16) | (yi & 65535)));
        pp_st_u32(m + 7 * 4u, ((u32)zi & 4294901760u) | ((u32)pp_f2i_s32(scale * 65536.0f) >> 16));
        pp_st_u32(m + 15 * 4u, (u32)((zi << 16) | (pp_f2i_s32(scale * 65536.0f) & 65535)));
        s = s * (f32)65536;
        a = pp_f2i_s32(pp_ld_f32(obj + 0 /*.rot*/ + 0 * 12u + 0 * 4u) * s);
        b = pp_f2i_s32(pp_ld_f32(obj + 0 /*.rot*/ + 0 * 12u + 1 * 4u) * s);
        pp_st_u32(m + 0 * 4u, ((u32)a & 4294901760u) | ((u32)b >> 16));
        pp_st_u32(m + 8 * 4u, (u32)((a << 16) | (b & 65535)));
        a = pp_f2i_s32(pp_ld_f32(obj + 0 /*.rot*/ + 0 * 12u + 2 * 4u) * s);
        pp_st_u32(m + 1 * 4u, (u32)a & 4294901760u);
        pp_st_u32(m + 9 * 4u, (u32)(a << 16));
        a = pp_f2i_s32(pp_ld_f32(obj + 0 /*.rot*/ + 1 * 12u + 0 * 4u) * s);
        b = pp_f2i_s32(pp_ld_f32(obj + 0 /*.rot*/ + 1 * 12u + 1 * 4u) * s);
        pp_st_u32(m + 2 * 4u, ((u32)a & 4294901760u) | ((u32)b >> 16));
        pp_st_u32(m + 10 * 4u, (u32)((a << 16) | (b & 65535)));
        a = pp_f2i_s32(pp_ld_f32(obj + 0 /*.rot*/ + 1 * 12u + 2 * 4u) * s);
        pp_st_u32(m + 3 * 4u, (u32)a & 4294901760u);
        pp_st_u32(m + 11 * 4u, (u32)(a << 16));
        a = pp_f2i_s32(pp_ld_f32(obj + 0 /*.rot*/ + 2 * 12u + 0 * 4u) * s);
        b = pp_f2i_s32(pp_ld_f32(obj + 0 /*.rot*/ + 2 * 12u + 1 * 4u) * s);
        pp_st_u32(m + 4 * 4u, ((u32)a & 4294901760u) | ((u32)b >> 16));
        pp_st_u32(m + 12 * 4u, (u32)((a << 16) | (b & 65535)));
        a = pp_f2i_s32(pp_ld_f32(obj + 0 /*.rot*/ + 2 * 12u + 2 * 4u) * s);
        pp_st_u32(m + 5 * 4u, (u32)a & 4294901760u);
        pp_st_u32(m + 13 * 4u, (u32)(a << 16));
    }
}

PPRet pp_thunk_func_8009D708(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_8009D708((s32)a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.f, (s32)a[4].v.i);
    return r;
}
const PPPortInfo pp_info_func_8009D708 = { "func_8009D708", 0x8009D708u, "iiifi", 'v', 32, pp_thunk_func_8009D708, 'g' };
