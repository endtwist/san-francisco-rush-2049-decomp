/* GENERATED FILE — build output of tools/port2/loop/gen.py. DO NOT EDIT.
 *   function : brake_force_apply
 *   ROM addr : 0x800AC75C   size: 196 bytes   batch: wave2/loop
 *   source   : SFRush2049-decomp/src/blob/groups/audio_frame_sync/group.c:brake_force_apply (draft_c candidate, NOT byte-matched; sliced)
 *   generator: port.py 1.1 (c17a3b7533) via tools/port2 pre-pass
 * Bar: behavioural identity with the ROM (gamecore/wave2/loop/test.sh oracle).
 * Hand fixes go in gamecore/wave2/loop/overrides/brake_force_apply.c. */
#include "pp_rt.h"

void pp_brake_force_apply(s32 arg0);

/* brake_force_apply @ 0x800AC75C: mechanically ported by port.py */
void pp_brake_force_apply(s32 arg0)
{
    PP_FRAME(_fp, 8);
    {
        pp_call_v(0x80006A00u, "iii", "osCreateMesgQueue", 3, pp_ai((u32)(((u32)(0x80156BB0u)))), pp_ai((u32)(((u32)(0x80156BD4u)))), pp_ai((u32)(1)));
        pp_call_v(0x80008380u, "ii", "osCreateViManager", 2, pp_ai((u32)(((u32)(0x80034690u)))), pp_ai((u32)(3)));
loop_1:
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)(0x80156BB0u)))), pp_ai((u32)((_fp + 0))), pp_ai((u32)(1))));
        pp_call_v(0x80097164u, "i", "func_80097164", 1, pp_ai((u32)(pp_ld_s32(0x801569ACu))));
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x80035440u)))), pp_ai((u32)((((u32)(0))))), pp_ai((u32)(1))));
        goto loop_1;
    }
}

PPRet pp_thunk_brake_force_apply(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_brake_force_apply((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_brake_force_apply = { "brake_force_apply", 0x800AC75Cu, "i", 'v', 32, pp_thunk_brake_force_apply, 'g' };
