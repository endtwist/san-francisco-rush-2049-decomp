/* GENERATED FILE — build output of tools/port2/loop/gen.py. DO NOT EDIT.
 *   function : world_trigger_check
 *   ROM addr : 0x800EDCE8   size: 216 bytes   batch: wave2/loop
 *   source   : SFRush2049-decomp/src/blob/groups/codex_defaults_a16/group.c:world_trigger_check (draft_c candidate, NOT byte-matched; sliced)
 *   generator: port.py 1.1 (c17a3b7533) via tools/port2 pre-pass
 * Bar: behavioural identity with the ROM (gamecore/wave2/loop/test.sh oracle).
 * Hand fixes go in gamecore/wave2/loop/overrides/world_trigger_check.c. */
#include "pp_rt.h"

void pp_world_trigger_check(void);

/* world_trigger_check @ 0x800EDCE8: mechanically ported by port.py */
void pp_world_trigger_check(void)
{
    {
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)(0x801461D0u)))), pp_ai((u32)(((u32)((((u32)(0))))))), pp_ai((u32)(1))));
        pp_call_v(0x800B6748u, "iiiiiii", "func_800B6748", 7, pp_ai((u32)(((u32)(0x80149B48u)))), pp_ai((u32)(0x80114748u)), pp_ai((u32)(0x80149D92u)), pp_ai((u32)(0x80149D9Eu)), pp_ai((u32)(0x80149DA0u)), pp_ai((u32)(0x80149B60u)), pp_ai((u32)(0x80149B70u)));
        ((s32)pp_call_i(0x800B4200u, "i", "slot_state_setup", 1, pp_ai((u32)(((s32)(pp_ld_s8(0x80149DA0u)))))));
        pp_st_s32(0x80149B88u, 0);
        if ((pp_ld_s32(0x8002AFC4u) >= 221))
            {
                pp_st_s32(0x80149B88u, 32768);
            }
        pp_st_s8(0x8011474Cu, ((s8)(0)));
        pp_st_s8(0x8011473Cu, ((s8)(0)));
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x801461D0u)))), pp_ai((u32)((((u32)(0))))), pp_ai((u32)(0))));
    }
}

PPRet pp_thunk_world_trigger_check(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_world_trigger_check();
    return r;
}
const PPPortInfo pp_info_world_trigger_check = { "world_trigger_check", 0x800EDCE8u, "", 'v', 32, pp_thunk_world_trigger_check, 'g' };
