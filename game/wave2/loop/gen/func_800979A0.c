/* GENERATED FILE — build output of tools/port2/loop/gen.py. DO NOT EDIT.
 *   function : func_800979A0
 *   ROM addr : 0x800979A0   size: 292 bytes   batch: wave2/loop
 *   source   : SFRush2049-decomp/cloud/work/frontier/dot_sequence_start_979a0_20261006/group/func_800979A0.c:func_800979A0 (attempt candidate, NOT byte-matched; sliced)
 *   generator: port.py 1.1 (c17a3b7533) via tools/port2 pre-pass
 * Bar: behavioural identity with the ROM (gamecore/wave2/loop/test.sh oracle).
 * Hand fixes go in gamecore/wave2/loop/overrides/func_800979A0.c. */
#include "pp_rt.h"

void pp_func_800979A0(s32 arg0, s32 arg1);

/* func_800979A0 @ 0x800979A0: mechanically ported by port.py */
void pp_func_800979A0(s32 arg0, s32 arg1)
{
    {
        u32 e;
        if ((((s32)(pp_ld_u8(0x80151960u))) == 0))
            {
                if (((pp_ld_s32(0x8011EAA0u) == (-1)) || (arg0 != pp_ld_s32(0x80151A6Cu))))
                    {
                        pp_st_s32(0x80151AD4u, ((s32)pp_call_i(0x80097798u, "iiiii", "audio_frame_sync", 5, pp_ai((u32)((arg0 + 10))), pp_ai((u32)(0)), pp_ai((u32)(0)), pp_ai((u32)(0)), pp_ai((u32)(((u32)(0)))))));
                        pp_call_v(0x8009638Cu, "i", "display_list_alloc", 1, pp_ai((u32)(pp_ld_s32(0x80151AD4u))));
                        pp_st_u32(0x80151ADCu, pp_call_i(0x80096298u, "i", "slot_value_get", 1, pp_ai((u32)(pp_ld_s32(0x80151AD4u)))));
                        (e = (u32)((0x8011F070u + (u32)(arg0) * 4u)));
                        ((s32)pp_call_i(0x8001536Cu, "iiiii", "func_8001536C", 5, pp_ai((u32)(pp_ld_u32(0x80152464u))), pp_ai((u32)(pp_ld_u16((e + 2 /*SeqEntry.h2*/)))), pp_ai((u32)(pp_ld_u32(0x801525FCu))), pp_ai((u32)(pp_ld_u32(0x80152690u))), pp_ai((u32)(pp_ld_u32(0x801526D8u)))));
                        pp_st_s32(0x8011EAA0u, ((s32)pp_call_i(0x800156E8u, "iiii", "func_800156E8", 4, pp_ai((u32)(pp_ld_u16((e + 2 /*SeqEntry.h2*/)))), pp_ai((u32)(((u16)(arg0)))), pp_ai((u32)(pp_ld_u32(0x80151ADCu))), pp_ai((u32)(((u32)(0)))))));
                        pp_st_s32(0x80151A6Cu, arg0);
                    }
            }
    }
}

PPRet pp_thunk_func_800979A0(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800979A0((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800979A0 = { "func_800979A0", 0x800979A0u, "ii", 'v', 32, pp_thunk_func_800979A0, 'g' };
