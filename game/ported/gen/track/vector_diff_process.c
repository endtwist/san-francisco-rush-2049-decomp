/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : vector_diff_process
 *   ROM addr : 0x800ACB74   size: 80 bytes   image: game (0x80086A50)
 *   subsystem: track
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_steering_sensitivity/group.c (byte-matched; lock src/blob/groups/frontier_steering_sensitivity/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/vector_diff_process.c (see docs/058). */
#include "pp_rt.h"

void pp_vector_diff_process(u32 origin, u32 basis, u32 position, u32 out);
static void pp_func_800A61B0(u32 arg0, u32 arg1, u32 arg2);

/* vector_diff_process @ 0x800ACB74: mechanically ported by port.py */
void pp_vector_diff_process(u32 origin, u32 basis, u32 position, u32 out)
{
    PP_FRAME(_fp, 16);
    {
        pp_st_f32(((_fp + 0) + (u32)(0) * 4u), (pp_ld_f32((position + (u32)(0) * 4u)) - pp_ld_f32((origin + (u32)(0) * 4u))));
        pp_st_f32(((_fp + 0) + (u32)(1) * 4u), (pp_ld_f32((position + (u32)(1) * 4u)) - pp_ld_f32((origin + (u32)(1) * 4u))));
        pp_st_f32(((_fp + 0) + (u32)(2) * 4u), (pp_ld_f32((position + (u32)(2) * 4u)) - pp_ld_f32((origin + (u32)(2) * 4u))));
        pp_func_800A61B0((_fp + 0), out, basis);
    }
}

PPRet pp_thunk_vector_diff_process(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_vector_diff_process((u32)a[0].v.i, (u32)a[1].v.i, (u32)a[2].v.i, (u32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_vector_diff_process = { "vector_diff_process", 0x800ACB74u, "iiii", 'v', 32, pp_thunk_vector_diff_process, 'g' };

static /* func_800A61B0 @ 0x800A61B0: mechanically ported by port.py */
void pp_func_800A61B0(u32 arg0, u32 arg1, u32 arg2)
{
    {
        pp_st_f32((arg1 + (u32)(0) * 4u), ((((pp_ld_f32((arg0 + (u32)(0) * 4u)) * pp_ld_f32((arg2 + (u32)(0) * 4u))) + (pp_ld_f32((arg0 + (u32)(1) * 4u)) * pp_ld_f32((arg2 + (u32)(1) * 4u))))) + (pp_ld_f32((arg0 + (u32)(2) * 4u)) * pp_ld_f32((arg2 + (u32)(2) * 4u)))));
        pp_st_f32((arg1 + (u32)(1) * 4u), ((((pp_ld_f32((arg0 + (u32)(0) * 4u)) * pp_ld_f32((arg2 + (u32)(3) * 4u))) + (pp_ld_f32((arg0 + (u32)(1) * 4u)) * pp_ld_f32((arg2 + (u32)(4) * 4u))))) + (pp_ld_f32((arg0 + (u32)(2) * 4u)) * pp_ld_f32((arg2 + (u32)(5) * 4u)))));
        pp_st_f32((arg1 + (u32)(2) * 4u), ((((pp_ld_f32((arg0 + (u32)(0) * 4u)) * pp_ld_f32((arg2 + (u32)(6) * 4u))) + (pp_ld_f32((arg0 + (u32)(1) * 4u)) * pp_ld_f32((arg2 + (u32)(7) * 4u))))) + (pp_ld_f32((arg0 + (u32)(2) * 4u)) * pp_ld_f32((arg2 + (u32)(8) * 4u)))));
    }
}
