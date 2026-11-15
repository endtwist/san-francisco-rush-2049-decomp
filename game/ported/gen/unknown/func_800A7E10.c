/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A7E10
 *   ROM addr : 0x800A7E10   size: 704 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800A7E10.c (byte-matched; lock src/blob/func_800A7E10.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800A7E10.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800A7E10(u32 min, u32 max, s16 idx);

/* func_800A7E10 @ 0x800A7E10: mechanically ported by port.py */
void pp_func_800A7E10(u32 min, u32 max, s16 idx)
{
    {
        u32 vtx;
        (vtx = (u32)((0x80157248u + (u32)(pp_ld_s32(0x80156CE0u)) * 16u)));
        ({ u32 _t1 = ((0x8012E700u + (u32)(idx) * 68u) + 4 /*.flags*/); pp_st_u32(_t1, (u32)((u32)pp_ld_u32(_t1) | (u32)(((u32)((((pp_ld_s32(0x80156CE0u) << 3)) | 7)))))); });
        ({ u32 _t2 = 0x80156CE0u; pp_st_s32(_t2, (s32)((s32)pp_ld_s32(_t2) + (s32)(8))); });
        if ((pp_ld_s32(0x80156D30u) < pp_ld_s32(0x80156CE0u)))
            {
                pp_st_s32(0x80156D30u, pp_ld_s32(0x80156CE0u));
            }
        pp_st_s16((((vtx + 0 /*.v*/) + 0 /*.ob*/) + (u32)(0) * 2u), pp_f2i_s16((pp_ld_f32((min + (u32)(0) * 4u)) * 0x1.0000000000000p+4f)));
        pp_st_s16((((vtx + 0 /*.v*/) + 0 /*.ob*/) + (u32)(1) * 2u), pp_f2i_s16((pp_ld_f32((min + (u32)(1) * 4u)) * 0x1.0000000000000p+4f)));
        pp_st_s16((((vtx + 0 /*.v*/) + 0 /*.ob*/) + (u32)(2) * 2u), pp_f2i_s16((pp_ld_f32((min + (u32)(2) * 4u)) * 0x1.0000000000000p+4f)));
        ({ u32 _o = vtx; vtx += 16u; _o; });
        pp_st_s16((((vtx + 0 /*.v*/) + 0 /*.ob*/) + (u32)(0) * 2u), pp_f2i_s16((pp_ld_f32((min + (u32)(0) * 4u)) * 0x1.0000000000000p+4f)));
        pp_st_s16((((vtx + 0 /*.v*/) + 0 /*.ob*/) + (u32)(1) * 2u), pp_f2i_s16((pp_ld_f32((min + (u32)(1) * 4u)) * 0x1.0000000000000p+4f)));
        pp_st_s16((((vtx + 0 /*.v*/) + 0 /*.ob*/) + (u32)(2) * 2u), pp_f2i_s16((pp_ld_f32((max + (u32)(2) * 4u)) * 0x1.0000000000000p+4f)));
        ({ u32 _o = vtx; vtx += 16u; _o; });
        pp_st_s16((((vtx + 0 /*.v*/) + 0 /*.ob*/) + (u32)(0) * 2u), pp_f2i_s16((pp_ld_f32((min + (u32)(0) * 4u)) * 0x1.0000000000000p+4f)));
        pp_st_s16((((vtx + 0 /*.v*/) + 0 /*.ob*/) + (u32)(1) * 2u), pp_f2i_s16((pp_ld_f32((max + (u32)(1) * 4u)) * 0x1.0000000000000p+4f)));
        pp_st_s16((((vtx + 0 /*.v*/) + 0 /*.ob*/) + (u32)(2) * 2u), pp_f2i_s16((pp_ld_f32((min + (u32)(2) * 4u)) * 0x1.0000000000000p+4f)));
        ({ u32 _o = vtx; vtx += 16u; _o; });
        pp_st_s16((((vtx + 0 /*.v*/) + 0 /*.ob*/) + (u32)(0) * 2u), pp_f2i_s16((pp_ld_f32((min + (u32)(0) * 4u)) * 0x1.0000000000000p+4f)));
        pp_st_s16((((vtx + 0 /*.v*/) + 0 /*.ob*/) + (u32)(1) * 2u), pp_f2i_s16((pp_ld_f32((max + (u32)(1) * 4u)) * 0x1.0000000000000p+4f)));
        pp_st_s16((((vtx + 0 /*.v*/) + 0 /*.ob*/) + (u32)(2) * 2u), pp_f2i_s16((pp_ld_f32((max + (u32)(2) * 4u)) * 0x1.0000000000000p+4f)));
        ({ u32 _o = vtx; vtx += 16u; _o; });
        pp_st_s16((((vtx + 0 /*.v*/) + 0 /*.ob*/) + (u32)(0) * 2u), pp_f2i_s16((pp_ld_f32((max + (u32)(0) * 4u)) * 0x1.0000000000000p+4f)));
        pp_st_s16((((vtx + 0 /*.v*/) + 0 /*.ob*/) + (u32)(1) * 2u), pp_f2i_s16((pp_ld_f32((min + (u32)(1) * 4u)) * 0x1.0000000000000p+4f)));
        pp_st_s16((((vtx + 0 /*.v*/) + 0 /*.ob*/) + (u32)(2) * 2u), pp_f2i_s16((pp_ld_f32((min + (u32)(2) * 4u)) * 0x1.0000000000000p+4f)));
        ({ u32 _o = vtx; vtx += 16u; _o; });
        pp_st_s16((((vtx + 0 /*.v*/) + 0 /*.ob*/) + (u32)(0) * 2u), pp_f2i_s16((pp_ld_f32((max + (u32)(0) * 4u)) * 0x1.0000000000000p+4f)));
        pp_st_s16((((vtx + 0 /*.v*/) + 0 /*.ob*/) + (u32)(1) * 2u), pp_f2i_s16((pp_ld_f32((min + (u32)(1) * 4u)) * 0x1.0000000000000p+4f)));
        pp_st_s16((((vtx + 0 /*.v*/) + 0 /*.ob*/) + (u32)(2) * 2u), pp_f2i_s16((pp_ld_f32((max + (u32)(2) * 4u)) * 0x1.0000000000000p+4f)));
        ({ u32 _o = vtx; vtx += 16u; _o; });
        pp_st_s16((((vtx + 0 /*.v*/) + 0 /*.ob*/) + (u32)(0) * 2u), pp_f2i_s16((pp_ld_f32((max + (u32)(0) * 4u)) * 0x1.0000000000000p+4f)));
        pp_st_s16((((vtx + 0 /*.v*/) + 0 /*.ob*/) + (u32)(1) * 2u), pp_f2i_s16((pp_ld_f32((max + (u32)(1) * 4u)) * 0x1.0000000000000p+4f)));
        pp_st_s16((((vtx + 0 /*.v*/) + 0 /*.ob*/) + (u32)(2) * 2u), pp_f2i_s16((pp_ld_f32((min + (u32)(2) * 4u)) * 0x1.0000000000000p+4f)));
        ({ u32 _o = vtx; vtx += 16u; _o; });
        pp_st_s16((((vtx + 0 /*.v*/) + 0 /*.ob*/) + (u32)(0) * 2u), pp_f2i_s16((pp_ld_f32((max + (u32)(0) * 4u)) * 0x1.0000000000000p+4f)));
        pp_st_s16((((vtx + 0 /*.v*/) + 0 /*.ob*/) + (u32)(1) * 2u), pp_f2i_s16((pp_ld_f32((max + (u32)(1) * 4u)) * 0x1.0000000000000p+4f)));
        pp_st_s16((((vtx + 0 /*.v*/) + 0 /*.ob*/) + (u32)(2) * 2u), pp_f2i_s16((pp_ld_f32((max + (u32)(2) * 4u)) * 0x1.0000000000000p+4f)));
    }
}

PPRet pp_thunk_func_800A7E10(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800A7E10((u32)a[0].v.i, (u32)a[1].v.i, (s16)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_func_800A7E10 = { "func_800A7E10", 0x800A7E10u, "iii", 'v', 32, pp_thunk_func_800A7E10, 'g' };
