/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : make_quat_from_uvs
 *   ROM addr : 0x800D14F4   size: 424 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/func_800D14F4.c (byte-matched; lock src/blob/func_800D14F4.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/math/make_quat_from_uvs.c (see docs/058). */
#include "pp_rt.h"

void pp_make_quat_from_uvs(u32 arg0, u32 arg1);

/* make_quat_from_uvs @ 0x800D14F4: mechanically ported by port.py */
void pp_make_quat_from_uvs(u32 arg0, u32 arg1)
{
    {
        f32 temp_f0;
        f32 temp_f12;
        f32 temp_f2;
        f32 new_var;
        temp_f0 = pp_ld_f32(arg0 + 0 * 1u);
        if (temp_f0 >= 0.0f)
            {
                temp_f2 = pp_ld_f32(arg0 + 32 * 1u);
                temp_f12 = pp_ld_f32(arg0 + 16 * 1u);
                if (temp_f2 + temp_f12 >= 0.0f)
                    {
                        new_var = (1.0f + temp_f0) + temp_f12;
                        pp_st_f32(arg1 + 0 * 1u, temp_f2 + new_var);
                        pp_st_f32(arg1 + 4 * 1u, pp_ld_f32(arg0 + 28 * 1u) - pp_ld_f32(arg0 + 20 * 1u));
                        pp_st_f32(arg1 + 8 * 1u, pp_ld_f32(arg0 + 8 * 1u) - pp_ld_f32(arg0 + 24 * 1u));
                        pp_st_f32(arg1 + 12 * 1u, pp_ld_f32(arg0 + 12 * 1u) - pp_ld_f32(arg0 + 4 * 1u));
                        return;
                    }
                pp_st_f32(arg1 + 0 * 1u, pp_ld_f32(arg0 + 28 * 1u) - pp_ld_f32(arg0 + 20 * 1u));
                pp_st_f32(arg1 + 4 * 1u, ((1.0f + pp_ld_f32(arg0 + 0 * 1u)) - pp_ld_f32(arg0 + 16 * 1u)) - pp_ld_f32(arg0 + 32 * 1u));
                pp_st_f32(arg1 + 8 * 1u, pp_ld_f32(arg0 + 12 * 1u) + pp_ld_f32(arg0 + 4 * 1u));
                pp_st_f32(arg1 + 12 * 1u, pp_ld_f32(arg0 + 8 * 1u) + pp_ld_f32(arg0 + 24 * 1u));
                return;
            }
        if (pp_ld_f32(arg0 + 32 * 1u) <= pp_ld_f32(arg0 + 16 * 1u))
            {
                pp_st_f32(arg1 + 0 * 1u, pp_ld_f32(arg0 + 8 * 1u) - pp_ld_f32(arg0 + 24 * 1u));
                pp_st_f32(arg1 + 4 * 1u, pp_ld_f32(arg0 + 12 * 1u) + pp_ld_f32(arg0 + 4 * 1u));
                pp_st_f32(arg1 + 8 * 1u, ((1.0f - pp_ld_f32(arg0 + 0 * 1u)) + pp_ld_f32(arg0 + 16 * 1u)) - pp_ld_f32(arg0 + 32 * 1u));
                pp_st_f32(arg1 + 12 * 1u, pp_ld_f32(arg0 + 28 * 1u) + pp_ld_f32(arg0 + 20 * 1u));
                return;
            }
        pp_st_f32(arg1 + 0 * 1u, pp_ld_f32(arg0 + 12 * 1u) - pp_ld_f32(arg0 + 4 * 1u));
        pp_st_f32(arg1 + 4 * 1u, pp_ld_f32(arg0 + 8 * 1u) + pp_ld_f32(arg0 + 24 * 1u));
        pp_st_f32(arg1 + 8 * 1u, pp_ld_f32(arg0 + 28 * 1u) + pp_ld_f32(arg0 + 20 * 1u));
        pp_st_f32(arg1 + 12 * 1u, ((1.0f - pp_ld_f32(arg0 + 0 * 1u)) - pp_ld_f32(arg0 + 16 * 1u)) + pp_ld_f32(arg0 + 32 * 1u));
    }
}

PPRet pp_thunk_make_quat_from_uvs(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_make_quat_from_uvs(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_make_quat_from_uvs = { "make_quat_from_uvs", 0x800D14F4u, "ii", 'v', 32, pp_thunk_make_quat_from_uvs, 'g' };
