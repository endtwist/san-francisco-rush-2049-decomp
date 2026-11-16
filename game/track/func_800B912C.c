/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800B912C
 *   ROM addr : 0x800B912C   size: 104 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/func_800B912C.c (byte-matched; lock src/blob/func_800B912C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800B912C.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800B912C(s32 arg0);

/* func_800B912C @ 0x800B912C: mechanically ported by port.py */
void pp_func_800B912C(s32 arg0)
{
    {
        pp_st_s32(0x80149818u, 0);
        pp_st_s32(0x80149B80u, 0);
        pp_call_v(0x800B90F8u, "", "func_800B90F8", 0);
        pp_call_v(0x80096130u, "i", "func_80096130", 1, pp_ai((u32)(pp_ld_s32(0x80143A18u))));
        pp_call_v(0x80096130u, "i", "func_80096130", 1, pp_ai((u32)(pp_ld_s32(0x80143A20u))));
        pp_call_v(0x80096130u, "i", "func_80096130", 1, pp_ai((u32)(pp_ld_s32(0x80143A28u))));
        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai((u32)(((u32)(0x80143A10u)))), pp_ai((u32)(0)), pp_ai((u32)(44u)));
    }
}

PPRet pp_thunk_func_800B912C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800B912C((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800B912C = { "func_800B912C", 0x800B912Cu, "i", 'v', 32, pp_thunk_func_800B912C, 'g' };
