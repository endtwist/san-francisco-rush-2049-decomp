/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800AD650
 *   ROM addr : 0x800AD650   size: 228 bytes   image: game (0x80086A50)
 *   subsystem: track
 *   source   : SFRush2049-decomp/src/blob/groups/func_800AD4C8/group.c (byte-matched; lock src/blob/groups/func_800AD4C8/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800AD650.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800AD650(u32 arg0, u32 arg1);

/* func_800AD650 @ 0x800AD650: mechanically ported by port.py */
void pp_func_800AD650(u32 arg0, u32 arg1)
{
    {
        u32 o = (u32)(((u32)(arg1)));
        u32 p = (u32)(((u32)(arg0)));
        pp_st_f32((o + (u32)(0) * 4u), (((f32)(pp_ld_s16((p + (u32)(0) * 2u)))) * 0x1.0000000000000p-14f));
        pp_st_f32((o + (u32)(1) * 4u), (((f32)(pp_ld_s16((p + (u32)(1) * 2u)))) * 0x1.0000000000000p-14f));
        pp_st_f32((o + (u32)(2) * 4u), (((f32)(pp_ld_s16((p + (u32)(2) * 2u)))) * 0x1.0000000000000p-14f));
        pp_st_f32((o + (u32)(3) * 4u), (((f32)(pp_ld_s16((p + (u32)(3) * 2u)))) * 0x1.0000000000000p-14f));
        pp_st_f32((o + (u32)(4) * 4u), (((f32)(pp_ld_s16((p + (u32)(4) * 2u)))) * 0x1.0000000000000p-14f));
        pp_st_f32((o + (u32)(5) * 4u), (((f32)(pp_ld_s16((p + (u32)(5) * 2u)))) * 0x1.0000000000000p-14f));
        pp_st_f32((o + (u32)(6) * 4u), (((f32)(pp_ld_s16((p + (u32)(6) * 2u)))) * 0x1.0000000000000p-14f));
        pp_st_f32((o + (u32)(7) * 4u), (((f32)(pp_ld_s16((p + (u32)(7) * 2u)))) * 0x1.0000000000000p-14f));
        pp_st_f32((o + (u32)(8) * 4u), (((f32)(pp_ld_s16((p + (u32)(8) * 2u)))) * 0x1.0000000000000p-14f));
    }
}

PPRet pp_thunk_func_800AD650(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800AD650((u32)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800AD650 = { "func_800AD650", 0x800AD650u, "ii", 'v', 32, pp_thunk_func_800AD650, 'g' };
