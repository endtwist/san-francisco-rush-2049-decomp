/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8009D708
 *   ROM addr : 0x8009D708   size: 660 bytes   image: game (0x80086A50)
 *   subsystem: track
 *   source   : SFRush2049-decomp/src/blob/func_8009D708.c (byte-matched; lock src/blob/func_8009D708.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8009D708.c (see docs/058). */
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
                (x = (f32)(pp_ld_f32(((obj + 36 /*.pos*/) + (u32)(0) * 4u))));
                (y = (f32)(pp_ld_f32(((obj + 36 /*.pos*/) + (u32)(1) * 4u))));
                (z = (f32)(pp_ld_f32(((obj + 36 /*.pos*/) + (u32)(2) * 4u))));
            }
        else
            {
                (x = (f32)((pp_ld_f32(((obj + 36 /*.pos*/) + (u32)(0) * 4u)) - pp_ld_f32((((0x80150B70u + (u32)(idx) * 152u) + 36 /*.pos*/) + (u32)(0) * 4u)))));
                (y = (f32)((pp_ld_f32(((obj + 36 /*.pos*/) + (u32)(1) * 4u)) - pp_ld_f32((((0x80150B70u + (u32)(idx) * 152u) + 36 /*.pos*/) + (u32)(1) * 4u)))));
                (z = (f32)((pp_ld_f32(((obj + 36 /*.pos*/) + (u32)(2) * 4u)) - pp_ld_f32((((0x80150B70u + (u32)(idx) * 152u) + 36 /*.pos*/) + (u32)(2) * 4u)))));
            }
        (s = (f32)(sqrtf((((x * x) + (y * y)) + (z * z)))));
        if ((s > 0x1.9000000000000p+10f))
            {
                (s = (f32)((0x1.9000000000000p+10f / s)));
                (x = (f32)((f32)x * (f32)(s)));
                (y = (f32)((f32)y * (f32)(s)));
                (z = (f32)((f32)z * (f32)(s)));
            }
        else
            {
                (s = (f32)(0x1.0000000000000p+0f));
            }
        (xi = (s32)(pp_f2i_s32((x * 0x1.0000000000000p+20f))));
        (yi = (s32)(pp_f2i_s32((y * 0x1.0000000000000p+20f))));
        (zi = (s32)(pp_f2i_s32((z * 0x1.0000000000000p+20f))));
        pp_st_u32((m + (u32)(6) * 4u), (((((u32)(xi)) & 4294901760u)) | ((((u32)(yi)) >> 16))));
        pp_st_u32((m + (u32)(14) * 4u), ((u32)((((xi << 16)) | ((yi & 65535))))));
        pp_st_u32((m + (u32)(7) * 4u), (((((u32)(zi)) & 4294901760u)) | ((((u32)(pp_f2i_s32(((scale * 0x1.0000000000000p+16f))))) >> 16))));
        pp_st_u32((m + (u32)(15) * 4u), ((u32)((((zi << 16)) | ((pp_f2i_s32(((scale * 0x1.0000000000000p+16f))) & 65535))))));
        (s = (f32)((f32)s * (f32)(((f32)(65536)))));
        (a = (s32)(pp_f2i_s32((pp_ld_f32((((obj + 0 /*.rot*/) + (u32)(0) * 12u) + (u32)(0) * 4u)) * s))));
        (b = (s32)(pp_f2i_s32((pp_ld_f32((((obj + 0 /*.rot*/) + (u32)(0) * 12u) + (u32)(1) * 4u)) * s))));
        pp_st_u32((m + (u32)(0) * 4u), (((((u32)(a)) & 4294901760u)) | ((((u32)(b)) >> 16))));
        pp_st_u32((m + (u32)(8) * 4u), ((u32)((((a << 16)) | ((b & 65535))))));
        (a = (s32)(pp_f2i_s32((pp_ld_f32((((obj + 0 /*.rot*/) + (u32)(0) * 12u) + (u32)(2) * 4u)) * s))));
        pp_st_u32((m + (u32)(1) * 4u), (((u32)(a)) & 4294901760u));
        pp_st_u32((m + (u32)(9) * 4u), ((u32)((a << 16))));
        (a = (s32)(pp_f2i_s32((pp_ld_f32((((obj + 0 /*.rot*/) + (u32)(1) * 12u) + (u32)(0) * 4u)) * s))));
        (b = (s32)(pp_f2i_s32((pp_ld_f32((((obj + 0 /*.rot*/) + (u32)(1) * 12u) + (u32)(1) * 4u)) * s))));
        pp_st_u32((m + (u32)(2) * 4u), (((((u32)(a)) & 4294901760u)) | ((((u32)(b)) >> 16))));
        pp_st_u32((m + (u32)(10) * 4u), ((u32)((((a << 16)) | ((b & 65535))))));
        (a = (s32)(pp_f2i_s32((pp_ld_f32((((obj + 0 /*.rot*/) + (u32)(1) * 12u) + (u32)(2) * 4u)) * s))));
        pp_st_u32((m + (u32)(3) * 4u), (((u32)(a)) & 4294901760u));
        pp_st_u32((m + (u32)(11) * 4u), ((u32)((a << 16))));
        (a = (s32)(pp_f2i_s32((pp_ld_f32((((obj + 0 /*.rot*/) + (u32)(2) * 12u) + (u32)(0) * 4u)) * s))));
        (b = (s32)(pp_f2i_s32((pp_ld_f32((((obj + 0 /*.rot*/) + (u32)(2) * 12u) + (u32)(1) * 4u)) * s))));
        pp_st_u32((m + (u32)(4) * 4u), (((((u32)(a)) & 4294901760u)) | ((((u32)(b)) >> 16))));
        pp_st_u32((m + (u32)(12) * 4u), ((u32)((((a << 16)) | ((b & 65535))))));
        (a = (s32)(pp_f2i_s32((pp_ld_f32((((obj + 0 /*.rot*/) + (u32)(2) * 12u) + (u32)(2) * 4u)) * s))));
        pp_st_u32((m + (u32)(5) * 4u), (((u32)(a)) & 4294901760u));
        pp_st_u32((m + (u32)(13) * 4u), ((u32)((a << 16))));
    }
}

PPRet pp_thunk_func_8009D708(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_8009D708((s32)a[0].v.i, (u32)a[1].v.i, (u32)a[2].v.i, (f32)a[3].v.f, (s32)a[4].v.i);
    return r;
}
const PPPortInfo pp_info_func_8009D708 = { "func_8009D708", 0x8009D708u, "iiifi", 'v', 32, pp_thunk_func_8009D708, 'g' };
