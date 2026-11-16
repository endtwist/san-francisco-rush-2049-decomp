/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800BFBE8
 *   ROM addr : 0x800BFBE8   size: 384 bytes   image: game (0x80086A50)
 *   subsystem: objects
 *   source   : SFRush2049-decomp/src/blob/func_800BFBE8.c (byte-matched; lock src/blob/func_800BFBE8.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800BFBE8.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800BFBE8(u32 mat, u32 q, s32 normal);

/* func_800BFBE8 @ 0x800BFBE8: mechanically ported by port.py */
void pp_func_800BFBE8(u32 mat, u32 q, s32 normal)
{
    {
        f32 s;
        f32 xs;
        f32 ys;
        f32 zs;
        if ((!normal))
            {
                f32 Nq;
                (Nq = (f32)(((((pp_ld_f32((q + (u32)(0) * 4u)) * pp_ld_f32((q + (u32)(0) * 4u))) + (pp_ld_f32((q + (u32)(1) * 4u)) * pp_ld_f32((q + (u32)(1) * 4u)))) + (pp_ld_f32((q + (u32)(2) * 4u)) * pp_ld_f32((q + (u32)(2) * 4u)))) + (pp_ld_f32((q + (u32)(3) * 4u)) * pp_ld_f32((q + (u32)(3) * 4u))))));
                (s = (f32)((((Nq > 0x0.0p+0f)) ? ((0x1.0000000000000p+1f / Nq)) : 0x0.0p+0f)));
            }
        else
            (s = (f32)(0x1.0000000000000p+1f));
        (xs = (f32)((pp_ld_f32((q + (u32)(0) * 4u)) * s)));
        (ys = (f32)((pp_ld_f32((q + (u32)(1) * 4u)) * s)));
        (zs = (f32)((pp_ld_f32((q + (u32)(2) * 4u)) * s)));
        {
            f32 xx = (f32)((pp_ld_f32((q + (u32)(0) * 4u)) * xs));
            f32 yy = (f32)((pp_ld_f32((q + (u32)(1) * 4u)) * ys));
            f32 zz = (f32)((pp_ld_f32((q + (u32)(2) * 4u)) * zs));
            pp_st_f32((mat + (u32)(0) * 4u), (0x1.0000000000000p+0f - ((yy + zz))));
            pp_st_f32((mat + (u32)(4) * 4u), (0x1.0000000000000p+0f - ((xx + zz))));
            pp_st_f32((mat + (u32)(8) * 4u), (0x1.0000000000000p+0f - ((xx + yy))));
        }
        {
            f32 xy = (f32)((pp_ld_f32((q + (u32)(0) * 4u)) * ys));
            f32 wz = (f32)((pp_ld_f32((q + (u32)(3) * 4u)) * zs));
            pp_st_f32((mat + (u32)(1) * 4u), (-((xy + wz))));
            pp_st_f32((mat + (u32)(3) * 4u), (-((xy - wz))));
        }
        {
            f32 yz = (f32)((pp_ld_f32((q + (u32)(1) * 4u)) * zs));
            f32 wx = (f32)((pp_ld_f32((q + (u32)(3) * 4u)) * xs));
            pp_st_f32((mat + (u32)(5) * 4u), (-((yz + wx))));
            pp_st_f32((mat + (u32)(7) * 4u), (-((yz - wx))));
        }
        {
            f32 xz = (f32)((pp_ld_f32((q + (u32)(0) * 4u)) * zs));
            f32 wy = (f32)((pp_ld_f32((q + (u32)(3) * 4u)) * ys));
            pp_st_f32((mat + (u32)(2) * 4u), (xz - wy));
            pp_st_f32((mat + (u32)(6) * 4u), (xz + wy));
        }
    }
}

PPRet pp_thunk_func_800BFBE8(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800BFBE8((u32)a[0].v.i, (u32)a[1].v.i, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_func_800BFBE8 = { "func_800BFBE8", 0x800BFBE8u, "iii", 'v', 32, pp_thunk_func_800BFBE8, 'g' };
