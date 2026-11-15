/* wave-2 ui (docs/040 A.2/B.4 behavioural identity; gamecore/wave2/ui/STATUS.md)
 *   function : func_800CCE5C
 *   ROM addr : 0x800CCE5C   size: 160 bytes   image: game
 *   source   : SFRush2049-decomp/cloud/work/workbench_pilot_W1/func_800CCE5C/best_2words_single_file.c : func_800CCE5C (attempt, slice)
 *   oracle   : PASS on its 8 designed direct lines (handle / object / record chain in free RDRAM, the pak writer 0x800A2504
 *              patched to a logging stub), appended to test/cases.txt; promoted by hand to gen/ in cleanup lane C1 (docs/122)
 *              after support/oracle_w2.c learned the shared oracle's poke= / patch= on direct lines (docs/116 sec. 5)
 * Written by tools/port2/ui/choose.py from a tools/port/port.py transform (or a
 * hand override in gamecore/wave2/ui/overrides/). Do not edit: fix the override. */
#include "pp_rt.h"

void pp_func_800CCE5C(u32 arg0, u32 arg1);

/* func_800CCE5C @ 0x800CCE5C: mechanically ported by port.py */
void pp_func_800CCE5C(u32 arg0, u32 arg1)
{
    {
        u32 sp24;
        if ((pp_ld_u32(((u32)((((u32)(((u32)(pp_ld_u32(arg0)))) + (u32)((44)) * 1u))))) != ((u32)((((u32)(0)))))))
            {
                (sp24 = (u32)(pp_ld_u32(pp_ld_u32(((u32)((((u32)(((u32)(pp_ld_u32(arg0)))) + (u32)((44)) * 1u))))))));
                if ((((s32)pp_call_i(0x800A1910u, "iii", "func_800A1910", 3, pp_ai((u32)((((u32)(((u32)(sp24))) + (u32)(60) * 1u)))), pp_ai((u32)(arg1)), pp_ai((u32)(11)))) != 0))
                    {
                        ((s32)pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai((u32)(((u32)(((u32)(pp_ld_u32(arg0)))) + (u32)(33) * 1u))), pp_ai((u32)(arg1)), pp_ai((u32)(11))));
                        ((s32)pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai((u32)((((u32)(((u32)(sp24))) + (u32)(60) * 1u)))), pp_ai((u32)(arg1)), pp_ai((u32)(11))));
                        pp_st_s32(((u32)((((u32)(((u32)(sp24))) + (u32)((56)) * 1u)))), ((s32)pp_call_i(0x800B466Cu, "ii", "format_string_parse", 2, pp_ai((u32)((((u32)(((u32)(sp24))) + (u32)(60) * 1u)))), pp_ai((u32)(11)))));
                        pp_call_v(0x800A2504u, "iii", "slot_state_lookup", 3, pp_ai((u32)(pp_ld_u32(((u32)((((u32)(((u32)(pp_ld_u32(arg0)))) + (u32)((8)) * 1u))))))), pp_ai((u32)(((u32)((((u32)(((u32)(sp24))) + (u32)(56) * 1u)))))), pp_ai((u32)(15)));
                    }
            }
    }
}

PPRet pp_thunk_func_800CCE5C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800CCE5C((u32)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800CCE5C = { "func_800CCE5C", 0x800CCE5Cu, "ii", 'v', 32, pp_thunk_func_800CCE5C, 'g' };
