/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A81FC
 *   ROM addr : 0x800A81FC   size: 136 bytes   image: game (0x80086A50)
 *   subsystem: inflate
 *   source   : SFRush2049-decomp/src/blob/groups/zlib_deflate/group.c (byte-matched; lock src/blob/groups/zlib_deflate/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800A81FC.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800A81FC(u32 s);

/* func_800A81FC @ 0x800A81FC: mechanically ported by port.py */
void pp_func_800A81FC(u32 s)
{
    {
        s32 n;
        for ((n = (s32)(0)); (n < (((256 + 1) + 29))); (n++))
            pp_st_u16(((((s + 120 /*internal_state.dyn_ltree*/) + (u32)(n) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.freq*/), ((u16)(0)));
        for ((n = (s32)(0)); (n < 30); (n++))
            pp_st_u16(((((s + 2412 /*internal_state.dyn_dtree*/) + (u32)(n) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.freq*/), ((u16)(0)));
        for ((n = (s32)(0)); (n < 19); (n++))
            pp_st_u16(((((s + 2656 /*internal_state.bl_tree*/) + (u32)(n) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.freq*/), ((u16)(0)));
        pp_st_u16(((((s + 120 /*internal_state.dyn_ltree*/) + (u32)(256) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.freq*/), ((u16)(1)));
        pp_st_u32((s + 5772 /*internal_state.opt_len*/), pp_st_u32((s + 5776 /*internal_state.static_len*/), ((u32)(0))));
        pp_st_u32((s + 5764 /*internal_state.last_lit*/), pp_st_u32((s + 5784 /*internal_state.matches*/), ((u32)(0))));
    }
}

PPRet pp_thunk_func_800A81FC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800A81FC((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800A81FC = { "func_800A81FC", 0x800A81FCu, "i", 'v', 32, pp_thunk_func_800A81FC, 'g' };
