/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800D6E00
 *   ROM addr : 0x800D6E00   size: 116 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800D6E00.c (byte-matched; lock src/blob/func_800D6E00.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800D6E00.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800D6E00(s32 arg0);

/* func_800D6E00 @ 0x800D6E00: mechanically ported by port.py */
void pp_func_800D6E00(s32 arg0)
{
    {
        u32 sp1C;
        u32 temp_v0;
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)(0x80142728u)))), pp_ai((u32)(((u32)((((u32)(0))))))), pp_ai((u32)(1))));
        (temp_v0 = (u32)(pp_call_i(0x80091B00u, "", "func_80091B00", 0)));
        (sp1C = (u32)(temp_v0));
        pp_st_s8(((u32)((((u32)(((u32)(temp_v0))) + (u32)((2)) * 1u)))), ((s8)(11)));
        pp_st_s8(((u32)((((u32)(((u32)(temp_v0))) + (u32)((4)) * 1u)))), ((s8)(arg0)));
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x80142728u)))), pp_ai((u32)((((u32)(0))))), pp_ai((u32)(0))));
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x801427A8u)))), pp_ai((u32)(((u32)(sp1C)))), pp_ai((u32)(0))));
    }
}

PPRet pp_thunk_func_800D6E00(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800D6E00((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800D6E00 = { "func_800D6E00", 0x800D6E00u, "i", 'v', 32, pp_thunk_func_800D6E00, 'g' };
