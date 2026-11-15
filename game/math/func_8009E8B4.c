/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8009E8B4
 *   ROM addr : 0x8009E8B4   size: 292 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/func_8009E8B4.c (byte-matched; lock src/blob/func_8009E8B4.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8009E8B4.c (see docs/058). */
#include "pp_rt.h"

void pp_func_8009E8B4(u32 matrix, u32 fixed);

/* func_8009E8B4 @ 0x8009E8B4: mechanically ported by port.py */
void pp_func_8009E8B4(u32 matrix, u32 fixed)
{
    {
        s32 i;
        s32 first;
        s32 second;
        u32 integer = (u32)(fixed);
        for ((i = (s32)(0)); (i < 3); (i++))
            {
                (first = (s32)(pp_f2i_s32((pp_ld_f32(((matrix + (u32)(i) * 16u) + (u32)(0) * 4u)) * 0x1.0000000000000p+16f))));
                (second = (s32)(pp_f2i_s32((pp_ld_f32(((matrix + (u32)(i) * 16u) + (u32)(1) * 4u)) * 0x1.0000000000000p+16f))));
                pp_st_u32(({ u32 _o = integer; integer += 4u; _o; }), (((((u32)(first)) & 4294901760u)) | ((((u32)(second)) >> 16))));
                pp_st_u32((integer + (u32)(7) * 4u), ((u32)((((first << 16)) | ((second & 65535))))));
                (first = (s32)(pp_f2i_s32((pp_ld_f32(((matrix + (u32)(i) * 16u) + (u32)(2) * 4u)) * 0x1.0000000000000p+16f))));
                pp_st_u32(({ u32 _o = integer; integer += 4u; _o; }), (((u32)(first)) & 4294901760u));
                pp_st_u32((integer + (u32)(7) * 4u), ((u32)((first << 16))));
            }
        pp_st_u32((integer + (u32)(0) * 4u), ((u32)(0)));
        pp_st_u32((integer + (u32)(8) * 4u), ((u32)(0)));
        pp_st_u32((integer + (u32)(1) * 4u), ((u32)(1)));
        pp_st_u32((integer + (u32)(9) * 4u), ((u32)(0)));
    }
}

PPRet pp_thunk_func_8009E8B4(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_8009E8B4((u32)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_8009E8B4 = { "func_8009E8B4", 0x8009E8B4u, "ii", 'v', 32, pp_thunk_func_8009E8B4, 'g' };
