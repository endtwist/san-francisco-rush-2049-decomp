/* GENERATED FILE — build output of tools/port2/loop/gen.py. DO NOT EDIT.
 *   function : func_800E7A98
 *   ROM addr : 0x800E7A98   size: 172 bytes   batch: wave2/loop
 *   source   : SFRush2049-decomp/cloud/work/frontier/w10f/func_800E7A98/best.c:func_800E7A98 (attempt candidate, NOT byte-matched; sliced)
 *   generator: port.py 1.1 (c17a3b7533) via tools/port2 pre-pass
 * Bar: behavioural identity with the ROM (gamecore/wave2/loop/test.sh oracle).
 * Hand fixes go in gamecore/wave2/loop/overrides/func_800E7A98.c. */
#include "pp_rt.h"

void pp_func_800E7A98(u32 heap);

/* func_800E7A98 @ 0x800E7A98: mechanically ported by port.py */
void pp_func_800E7A98(u32 heap)
{
    {
        u32 p;
        u32 h;
        u32 next;
        if ((heap == ((u32)((((u32)(0)))))))
            {
            }
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(0x80152770u)), pp_ai((u32)(((u32)((((u32)(0))))))), pp_ai((u32)(1))));
        if ((heap != ((u32)((((u32)(0)))))))
            {
                (h = (u32)(heap));
                (next = (u32)(pp_ld_u32(0x801527C8u)));
            }
        else
            {
                (next = (u32)(pp_ld_u32(0x801527C8u)));
                (h = (u32)(next));
            }
        while ((next != ((u32)((((u32)(0)))))))
            {
                (p = (u32)(next));
                (next = (u32)(pp_ld_u32((p + 4 /*Heap.next*/))));
                if ((next == h))
                    {
                        pp_st_u32((p + 4 /*Heap.next*/), pp_ld_u32((h + 4 /*Heap.next*/)));
                        break;
                    }
            }
        pp_call_v(0x80095FD8u, "ii", "audio_reverb_update", 2, pp_ai((u32)(((u32)(h)))), pp_ai((u32)(1)));
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x80152770u)), pp_ai((u32)((((u32)(0))))), pp_ai((u32)(0))));
    }
}

PPRet pp_thunk_func_800E7A98(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800E7A98((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800E7A98 = { "func_800E7A98", 0x800E7A98u, "i", 'v', 32, pp_thunk_func_800E7A98, 'g' };
