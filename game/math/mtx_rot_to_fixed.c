/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : mtx_rot_to_fixed
 *   ROM addr : 0x8009E8B4   size: 292 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/func_8009E8B4.c (byte-matched; lock src/blob/func_8009E8B4.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/math/mtx_rot_to_fixed.c (see docs/058). */
#include "pp_rt.h"

void pp_mtx_rot_to_fixed(u32 matrix, u32 fixed);

/* mtx_rot_to_fixed @ 0x8009E8B4: mechanically ported by port.py */
void pp_mtx_rot_to_fixed(u32 matrix, u32 fixed)
{
    {
        s32 i;
        s32 first;
        s32 second;
        u32 integer = fixed;
        for (i = 0; i < 3; i++)
            {
                first = pp_f2i_s32(pp_ld_f32(matrix + (u32)i * 16u + 0 * 4u) * 65536.0f);
                second = pp_f2i_s32(pp_ld_f32(matrix + (u32)i * 16u + 1 * 4u) * 65536.0f);
                pp_st_u32(({ u32 _o = integer; integer += 4u; _o; }), ((u32)first & 4294901760u) | ((u32)second >> 16));
                pp_st_u32(integer + 7 * 4u, (u32)((first << 16) | (second & 65535)));
                first = pp_f2i_s32(pp_ld_f32(matrix + (u32)i * 16u + 2 * 4u) * 65536.0f);
                pp_st_u32(({ u32 _o = integer; integer += 4u; _o; }), (u32)first & 4294901760u);
                pp_st_u32(integer + 7 * 4u, (u32)(first << 16));
            }
        pp_st_u32(integer + 0 * 4u, 0);
        pp_st_u32(integer + 8 * 4u, 0);
        pp_st_u32(integer + 1 * 4u, 1);
        pp_st_u32(integer + 9 * 4u, 0);
    }
}

PPRet pp_thunk_mtx_rot_to_fixed(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_mtx_rot_to_fixed(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_mtx_rot_to_fixed = { "mtx_rot_to_fixed", 0x8009E8B4u, "ii", 'v', 32, pp_thunk_mtx_rot_to_fixed, 'g' };
