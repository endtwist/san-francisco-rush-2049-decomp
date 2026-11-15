/* GENERATED FILE — build output of tools/port2/loop/gen.py. DO NOT EDIT.
 *   function : fp_call_wrapper
 *   ROM addr : 0x800AC6F4   size: 104 bytes   batch: wave2/loop
 *   source   : SFRush2049-decomp/src/blob/groups/audio_frame_sync/group.c:fp_call_wrapper (draft_c candidate, NOT byte-matched; sliced)
 *   generator: port.py 1.1 (c17a3b7533) via tools/port2 pre-pass
 * Bar: behavioural identity with the ROM (gamecore/wave2/loop/test.sh oracle).
 * Hand fixes go in gamecore/wave2/loop/overrides/fp_call_wrapper.c. */
#include "pp_rt.h"

void pp_fp_call_wrapper(s32 arg0);

/* fp_call_wrapper @ 0x800AC6F4: mechanically ported by port.py */
void pp_fp_call_wrapper(s32 arg0)
{
    {
        pp_call_v(0x80096CA8u, "ii", "func_80096CA8", 2, pp_ai((u32)(arg0)), pp_ai((u32)(0)));
    }
}

PPRet pp_thunk_fp_call_wrapper(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_fp_call_wrapper((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_fp_call_wrapper = { "fp_call_wrapper", 0x800AC6F4u, "i", 'v', 32, pp_thunk_fp_call_wrapper, 'g' };
