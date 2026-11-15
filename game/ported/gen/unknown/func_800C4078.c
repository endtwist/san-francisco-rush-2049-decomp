/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800C4078
 *   ROM addr : 0x800C4078   size: 112 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800C4078.c (byte-matched; lock src/blob/func_800C4078.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800C4078.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800C4078(s16 arg0);

/* func_800C4078 @ 0x800C4078: mechanically ported by port.py */
void pp_func_800C4078(s16 arg0)
{
    {
        u32 car;
        (car = (u32)(((u32)(((0x80152818u + (u32)(arg0) * 952u))))));
        pp_st_s16((((u32)((((u32)(car) + (u32)(826) * 1u))))), pp_ld_s16((((u32)((((u32)((((u32)((0x80151D18u))))) + (u32)(((((((s32)(pp_ld_s16((((u32)((((u32)(car) + (u32)(828) * 1u)))))))) * 2)) + ((((s32)(pp_ld_s16((((u32)((((u32)((((u32)((0x8014AA32u))))) + (u32)(((((s32)(arg0)) * 2056))) * 1u)))))))) * 80))))) * 1u)))))));
    }
}

PPRet pp_thunk_func_800C4078(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800C4078((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800C4078 = { "func_800C4078", 0x800C4078u, "i", 'v', 32, pp_thunk_func_800C4078, 'g' };
