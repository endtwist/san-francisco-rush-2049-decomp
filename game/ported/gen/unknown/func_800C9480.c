/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800C9480
 *   ROM addr : 0x800C9480   size: 168 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800C9480.c (byte-matched; lock src/blob/func_800C9480.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800C9480.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800C9480(void);

/* func_800C9480 @ 0x800C9480: mechanically ported by port.py */
void pp_func_800C9480(void)
{
    {
        s32 i;
        s32 j;
        s32 k;
        pp_call_v(0x800C9404u, "", "draw_minimap", 0);
        for ((i = (s32)(0)); (i < 12); (i++))
            for ((j = (s32)(0)); (j < 3); (j++))
                for ((k = (s32)(0)); (k < 5); (k++))
                    pp_st_s32(((((0x80151690u + (u32)(i) * 60u) + 0 /*Table.value*/) + (u32)(j) * 20u) + (u32)(k) * 4u), (-1));
        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai((u32)(((u32)(0x80151968u)))), pp_ai((u32)(0)), pp_ai((u32)(((u32)(260)))));
        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai((u32)(((u32)(0x80151A78u)))), pp_ai((u32)(0)), pp_ai((u32)(((u32)(40)))));
    }
}

PPRet pp_thunk_func_800C9480(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800C9480();
    return r;
}
const PPPortInfo pp_info_func_800C9480 = { "func_800C9480", 0x800C9480u, "", 'v', 32, pp_thunk_func_800C9480, 'g' };
