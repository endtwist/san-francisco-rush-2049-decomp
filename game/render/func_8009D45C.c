/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8009D45C
 *   ROM addr : 0x8009D45C   size: 684 bytes   image: game (0x80086A50)
 *   subsystem: track
 *   source   : SFRush2049-decomp/src/blob/func_8009D45C.c (byte-matched; lock src/blob/func_8009D45C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8009D45C.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_8009D45C(s32 idx, u32 src, u32 out, f32 w, s32 absolute);

/* func_8009D45C @ 0x8009D45C: mechanically ported by port.py */
s32 pp_func_8009D45C(s32 idx, u32 src, u32 out, f32 w, s32 absolute)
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
        u32 o = (u32)(((u32)(out)));
        if ((absolute != 0))
            {
                (x = (f32)(pp_ld_f32(((src + 36 /*.pos*/) + (u32)(0) * 4u))));
                (y = (f32)(pp_ld_f32(((src + 36 /*.pos*/) + (u32)(1) * 4u))));
                (z = (f32)(pp_ld_f32(((src + 36 /*.pos*/) + (u32)(2) * 4u))));
            }
        else
            {
                (x = (f32)((pp_ld_f32(((src + 36 /*.pos*/) + (u32)(0) * 4u)) - pp_ld_f32((((0x80150B70u + (u32)(idx) * 152u) + 36 /*.pos*/) + (u32)(0) * 4u)))));
                (y = (f32)((pp_ld_f32(((src + 36 /*.pos*/) + (u32)(1) * 4u)) - pp_ld_f32((((0x80150B70u + (u32)(idx) * 152u) + 36 /*.pos*/) + (u32)(1) * 4u)))));
                (z = (f32)((pp_ld_f32(((src + 36 /*.pos*/) + (u32)(2) * 4u)) - pp_ld_f32((((0x80150B70u + (u32)(idx) * 152u) + 36 /*.pos*/) + (u32)(2) * 4u)))));
            }
        if (((x <= (-0x1.0000000000000p+11f)) || (x >= 0x1.0000000000000p+11f)))
            {
                return 0;
            }
        if (((y <= (-0x1.0000000000000p+11f)) || (y >= 0x1.0000000000000p+11f)))
            {
                return 0;
            }
        if (((z <= (-0x1.0000000000000p+11f)) || (z >= 0x1.0000000000000p+11f)))
            {
                return 0;
            }
        (a = (s32)(pp_f2i_s32(((x * 0x1.0000000000000p+20f)))));
        (b = (s32)(pp_f2i_s32(((y * 0x1.0000000000000p+20f)))));
        (c = (s32)(pp_f2i_s32(((z * 0x1.0000000000000p+20f)))));
        (d = (s32)(pp_f2i_s32(((w * 0x1.0000000000000p+16f)))));
        pp_st_u32((o + (u32)(6) * 4u), ((((((u32)(a)) & 4294901760u)) | ((((u32)(b)) >> 16)))));
        pp_st_u32((o + (u32)(14) * 4u), ((((((u32)(a)) << 16)) | ((((u32)(b)) & ((u32)(65535)))))));
        pp_st_u32((o + (u32)(7) * 4u), ((((((u32)(c)) & 4294901760u)) | ((((u32)(d)) >> 16)))));
        pp_st_u32((o + (u32)(15) * 4u), ((((((u32)(c)) << 16)) | ((((u32)(d)) & ((u32)(65535)))))));
        (sc = (f32)(0x1.0000000000000p+16f));
        (a = (s32)(pp_f2i_s32(((pp_ld_f32(((src + 0 /*.m*/) + (u32)(0) * 4u)) * sc)))));
        (b = (s32)(pp_f2i_s32(((pp_ld_f32(((src + 0 /*.m*/) + (u32)(1) * 4u)) * sc)))));
        pp_st_u32((o + (u32)(0) * 4u), ((((((u32)(a)) & 4294901760u)) | ((((u32)(b)) >> 16)))));
        pp_st_u32((o + (u32)(8) * 4u), ((((((u32)(a)) << 16)) | ((((u32)(b)) & ((u32)(65535)))))));
        (a = (s32)(pp_f2i_s32(((pp_ld_f32(((src + 0 /*.m*/) + (u32)(2) * 4u)) * sc)))));
        pp_st_u32((o + (u32)(1) * 4u), ((((((u32)(a)) & 4294901760u)) | ((((u32)((0))) >> 16)))));
        pp_st_u32((o + (u32)(9) * 4u), ((((((u32)(a)) << 16)) | ((((u32)((0))) & ((u32)(65535)))))));
        (a = (s32)(pp_f2i_s32(((pp_ld_f32(((src + 0 /*.m*/) + (u32)(3) * 4u)) * sc)))));
        (b = (s32)(pp_f2i_s32(((pp_ld_f32(((src + 0 /*.m*/) + (u32)(4) * 4u)) * sc)))));
        pp_st_u32((o + (u32)(2) * 4u), ((((((u32)(a)) & 4294901760u)) | ((((u32)(b)) >> 16)))));
        pp_st_u32((o + (u32)(10) * 4u), ((((((u32)(a)) << 16)) | ((((u32)(b)) & ((u32)(65535)))))));
        (a = (s32)(pp_f2i_s32(((pp_ld_f32(((src + 0 /*.m*/) + (u32)(5) * 4u)) * sc)))));
        pp_st_u32((o + (u32)(3) * 4u), ((((((u32)(a)) & 4294901760u)) | ((((u32)((0))) >> 16)))));
        pp_st_u32((o + (u32)(11) * 4u), ((((((u32)(a)) << 16)) | ((((u32)((0))) & ((u32)(65535)))))));
        (a = (s32)(pp_f2i_s32(((pp_ld_f32(((src + 0 /*.m*/) + (u32)(6) * 4u)) * sc)))));
        (b = (s32)(pp_f2i_s32(((pp_ld_f32(((src + 0 /*.m*/) + (u32)(7) * 4u)) * sc)))));
        pp_st_u32((o + (u32)(4) * 4u), ((((((u32)(a)) & 4294901760u)) | ((((u32)(b)) >> 16)))));
        pp_st_u32((o + (u32)(12) * 4u), ((((((u32)(a)) << 16)) | ((((u32)(b)) & ((u32)(65535)))))));
        (a = (s32)(pp_f2i_s32(((pp_ld_f32(((src + 0 /*.m*/) + (u32)(8) * 4u)) * sc)))));
        pp_st_u32((o + (u32)(5) * 4u), ((((((u32)(a)) & 4294901760u)) | ((((u32)((0))) >> 16)))));
        pp_st_u32((o + (u32)(13) * 4u), ((((((u32)(a)) << 16)) | ((((u32)((0))) & ((u32)(65535)))))));
        return 1;
    }
}

PPRet pp_thunk_func_8009D45C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_8009D45C((s32)a[0].v.i, (u32)a[1].v.i, (u32)a[2].v.i, (f32)a[3].v.f, (s32)a[4].v.i);
    return r;
}
const PPPortInfo pp_info_func_8009D45C = { "func_8009D45C", 0x8009D45Cu, "iiifi", 'i', 32, pp_thunk_func_8009D45C, 'g' };
