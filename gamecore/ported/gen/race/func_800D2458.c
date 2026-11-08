/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800D2458
 *   ROM addr : 0x800D2458   size: 112 bytes   image: game (0x80086A50)
 *   subsystem: race
 *   source   : SFRush2049-decomp/src/blob/func_800D2458.c (byte-matched; lock src/blob/func_800D2458.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800D2458.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800D2458(s32 arg0, f32 arg1);

/* func_800D2458 @ 0x800D2458: mechanically ported by port.py */
void pp_func_800D2458(s32 arg0, f32 arg1)
{
    {
        u32 temp_v1;
        ;
        pp_st_f32(((0x80142740u) + (u32)(arg0) * 4u), 0x1.8000000000000p+2f);
        pp_st_f32(((0x80142770u) + (u32)(arg0) * 4u), (arg1 - pp_ld_f32((((0x80142AC8u) + (u32)(arg0) * 4u)))));
        pp_st_f32((((0x80142AC8u) + (u32)(arg0) * 4u)), arg1);
        ((s32)pp_call_i(0x800D2128u, "fii", "func_800D2128", 3, pp_af(arg1), pp_ai((u32)(((u32)(((u32)(((arg0 * 8))) * 1u + (u32)((0x80143AC8u))))))), pp_ai((u32)(102))));
    }
}

PPRet pp_thunk_func_800D2458(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800D2458((s32)a[0].v.i, (f32)a[1].v.f);
    return r;
}
const PPPortInfo pp_info_func_800D2458 = { "func_800D2458", 0x800D2458u, "if", 'v', 32, pp_thunk_func_800D2458, 'g' };
