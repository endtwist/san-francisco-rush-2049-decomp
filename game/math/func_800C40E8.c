/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800C40E8
 *   ROM addr : 0x800C40E8   size: 152 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800C40E8.c (byte-matched; lock src/blob/func_800C40E8.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/math/func_800C40E8.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800C40E8(f32 sine, f32 cosine, u32 m);

/* func_800C40E8 @ 0x800C40E8: mechanically ported by port.py */
void pp_func_800C40E8(f32 sine, f32 cosine, u32 m)
{
    {
        f32 result;
        result = pp_ld_f32(m + 0 * 12u + 0 * 4u) * cosine + pp_ld_f32(m + 2 * 12u + 0 * 4u) * sine;
        pp_st_f32(m + 2 * 12u + 0 * 4u, pp_ld_f32(m + 2 * 12u + 0 * 4u) * cosine - pp_ld_f32(m + 0 * 12u + 0 * 4u) * sine);
        pp_st_f32(m + 0 * 12u + 0 * 4u, result);
        result = pp_ld_f32(m + 0 * 12u + 1 * 4u) * cosine + pp_ld_f32(m + 2 * 12u + 1 * 4u) * sine;
        pp_st_f32(m + 2 * 12u + 1 * 4u, pp_ld_f32(m + 2 * 12u + 1 * 4u) * cosine - pp_ld_f32(m + 0 * 12u + 1 * 4u) * sine);
        pp_st_f32(m + 0 * 12u + 1 * 4u, result);
        result = pp_ld_f32(m + 0 * 12u + 2 * 4u) * cosine + pp_ld_f32(m + 2 * 12u + 2 * 4u) * sine;
        pp_st_f32(m + 2 * 12u + 2 * 4u, pp_ld_f32(m + 2 * 12u + 2 * 4u) * cosine - pp_ld_f32(m + 0 * 12u + 2 * 4u) * sine);
        pp_st_f32(m + 0 * 12u + 2 * 4u, result);
    }
}

PPRet pp_thunk_func_800C40E8(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800C40E8(a[0].v.f, a[1].v.f, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_func_800C40E8 = { "func_800C40E8", 0x800C40E8u, "ffi", 'v', 32, pp_thunk_func_800C40E8, 'g' };
