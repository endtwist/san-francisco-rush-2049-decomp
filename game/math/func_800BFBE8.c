/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800BFBE8
 *   ROM addr : 0x800BFBE8   size: 384 bytes   image: game (0x80086A50)
 *   subsystem: objects
 *   source   : SFRush2049-decomp/src/blob/func_800BFBE8.c (byte-matched; lock src/blob/func_800BFBE8.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/math/func_800BFBE8.c (see docs/058). */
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
        if (!normal)
            {
                f32 Nq;
                Nq = ((pp_ld_f32(q + 0 * 4u) * pp_ld_f32(q + 0 * 4u) + pp_ld_f32(q + 1 * 4u) * pp_ld_f32(q + 1 * 4u)) + pp_ld_f32(q + 2 * 4u) * pp_ld_f32(q + 2 * 4u)) + pp_ld_f32(q + 3 * 4u) * pp_ld_f32(q + 3 * 4u);
                s = Nq > 0.0f ? 2.0f / Nq : 0.0f;
            }
        else
            s = 2.0f;
        xs = pp_ld_f32(q + 0 * 4u) * s;
        ys = pp_ld_f32(q + 1 * 4u) * s;
        zs = pp_ld_f32(q + 2 * 4u) * s;
        {
            f32 xx = pp_ld_f32(q + 0 * 4u) * xs;
            f32 yy = pp_ld_f32(q + 1 * 4u) * ys;
            f32 zz = pp_ld_f32(q + 2 * 4u) * zs;
            pp_st_f32(mat + 0 * 4u, 1.0f - (yy + zz));
            pp_st_f32(mat + 4 * 4u, 1.0f - (xx + zz));
            pp_st_f32(mat + 8 * 4u, 1.0f - (xx + yy));
        }
        {
            f32 xy = pp_ld_f32(q + 0 * 4u) * ys;
            f32 wz = pp_ld_f32(q + 3 * 4u) * zs;
            pp_st_f32(mat + 1 * 4u, -(xy + wz));
            pp_st_f32(mat + 3 * 4u, -(xy - wz));
        }
        {
            f32 yz = pp_ld_f32(q + 1 * 4u) * zs;
            f32 wx = pp_ld_f32(q + 3 * 4u) * xs;
            pp_st_f32(mat + 5 * 4u, -(yz + wx));
            pp_st_f32(mat + 7 * 4u, -(yz - wx));
        }
        {
            f32 xz = pp_ld_f32(q + 0 * 4u) * zs;
            f32 wy = pp_ld_f32(q + 3 * 4u) * ys;
            pp_st_f32(mat + 2 * 4u, xz - wy);
            pp_st_f32(mat + 6 * 4u, xz + wy);
        }
    }
}

PPRet pp_thunk_func_800BFBE8(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800BFBE8(a[0].v.i, a[1].v.i, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_func_800BFBE8 = { "func_800BFBE8", 0x800BFBE8u, "iii", 'v', 32, pp_thunk_func_800BFBE8, 'g' };
