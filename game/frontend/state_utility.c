/* GENERATED FILE — build output of tools/port2/loop/gen.py. DO NOT EDIT.
 *   function : state_utility
 *   ROM addr : 0x800B71D4   size: 396 bytes   batch: wave2/loop
 *   source   : SFRush2049-decomp/cloud/work/ipa-groups/codex_state_utility_a8/group.c:state_utility (attempt candidate, NOT byte-matched; sliced)
 *   generator: port.py 1.1 (c17a3b7533) via tools/port2 pre-pass
 * Bar: behavioural identity with the ROM (gamecore/wave2/loop/test.sh oracle).
 * Hand fixes go in gamecore/wave2/loop/overrides/state_utility.c. */
#include "pp_rt.h"

void pp_state_utility(s16 x, s16 y, u32 object);

/* state_utility @ 0x800B71D4: mechanically ported by port.py */
void pp_state_utility(s16 x, s16 y, u32 object)
{
    {
        if ((pp_ld_s32(0x80118E20u) == 1))
            {
                (x = (s16)((u32)x - (u32)((pp_call_i(0x800B3FA4u, "ii", "object_manager_update", 2, pp_ai((u32)(object)), pp_ai((u32)((-1)))) >> 1))));
            }
        else
            if ((pp_ld_s32(0x80118E20u) == 2))
                {
                    (x = (s16)((u32)x - (u32)(pp_call_i(0x800B3FA4u, "ii", "object_manager_update", 2, pp_ai((u32)(object)), pp_ai((u32)((-1)))))));
                }
        if ((pp_ld_s32(0x80118E24u) == 1))
            {
                (y = (s16)((s32)y - (s32)(pp_div_s32(((s32)(((s16)pp_call_i(0x800B7128u, "", "object_bytes23_sum", 0)))), 2))));
            }
        else
            if ((pp_ld_s32(0x80118E24u) == 4))
                {
                    (y = (s16)((s32)y - (s32)(((s32)(((s16)pp_call_i(0x800B7128u, "", "object_bytes23_sum", 0)))))));
                }
        if ((((s32)(x)) != (-32768)))
            pp_st_s16(0x80149D92u, x);
        if ((((s32)(y)) != (-32768)))
            pp_st_s16(0x80149D9Eu, y);
        pp_call_v(0x800B6BECu, "ii", "menu_input_process", 2, pp_ai((u32)(object)), pp_ai((u32)((-1))));
    }
}

PPRet pp_thunk_state_utility(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_state_utility((s16)a[0].v.i, (s16)a[1].v.i, (u32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_state_utility = { "state_utility", 0x800B71D4u, "iii", 'v', 32, pp_thunk_state_utility, 'g' };
