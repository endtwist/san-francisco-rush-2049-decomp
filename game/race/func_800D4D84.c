/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800D4D84
 *   ROM addr : 0x800D4D84   size: 120 bytes   image: game (0x80086A50)
 *   subsystem: race
 *   source   : SFRush2049-decomp/src/blob/func_800D4D84.c (byte-matched; lock src/blob/func_800D4D84.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800D4D84.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800D4D84(s32 arg0, s32 arg1);

/* func_800D4D84 @ 0x800D4D84: mechanically ported by port.py */
void pp_func_800D4D84(s32 arg0, s32 arg1)
{
    {
        f32 temp_f0;
        u32 p;
        (p = (u32)(((u32)((((u32)(((arg0 * 2056))) * 1u + (u32)((((u32)((0x8014A250u)))))))))));
        (temp_f0 = (f32)(pp_ld_f32((((u32)((((u32)(p) + (u32)(2036) * 1u))))))));
        pp_st_f32((((u32)((((u32)(p) + (u32)(1844) * 1u))))), pp_ld_f32((((u32)((((u32)(p) + (u32)(532) * 1u)))))));
        pp_st_f32((((u32)((((u32)(p) + (u32)(1848) * 1u))))), pp_ld_f32((((u32)((((u32)(p) + (u32)(536) * 1u)))))));
        pp_st_f32((((u32)((((u32)(p) + (u32)(1852) * 1u))))), pp_ld_f32((((u32)((((u32)(p) + (u32)(540) * 1u)))))));
        pp_st_f32((((u32)((((u32)(p) + (u32)(1856) * 1u))))), (pp_ld_f32((((u32)((((u32)(p) + (u32)(544) * 1u)))))) * temp_f0));
        pp_st_f32((((u32)((((u32)(p) + (u32)(1860) * 1u))))), (pp_ld_f32((((u32)((((u32)(p) + (u32)(548) * 1u)))))) * temp_f0));
        pp_st_f32((((u32)((((u32)(p) + (u32)(1864) * 1u))))), (pp_ld_f32((((u32)((((u32)(p) + (u32)(552) * 1u)))))) * temp_f0));
        pp_st_f32((((u32)((((u32)(p) + (u32)(1868) * 1u))))), pp_ld_f32((((u32)((((u32)(p) + (u32)(556) * 1u)))))));
        pp_st_f32((((u32)((((u32)(p) + (u32)(1872) * 1u))))), pp_ld_f32((((u32)((((u32)(p) + (u32)(560) * 1u)))))));
        pp_st_f32((((u32)((((u32)(p) + (u32)(1876) * 1u))))), pp_ld_f32((((u32)((((u32)(p) + (u32)(564) * 1u)))))));
    }
}

PPRet pp_thunk_func_800D4D84(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800D4D84((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800D4D84 = { "func_800D4D84", 0x800D4D84u, "ii", 'v', 32, pp_thunk_func_800D4D84, 'g' };
