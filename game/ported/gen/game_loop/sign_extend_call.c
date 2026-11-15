/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : sign_extend_call
 *   ROM addr : 0x8008E398   size: 40 bytes   image: game (0x80086A50)
 *   subsystem: game_loop
 *   source   : SFRush2049-decomp/src/blob/groups/dot_sign_extend/group.c (byte-matched; lock src/blob/groups/dot_sign_extend/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/sign_extend_call.c (see docs/058). */
#include "pp_rt.h"

void pp_sign_extend_call(u32 value, u32 data, s32 index, u32 flags);

/* sign_extend_call @ 0x8008E398: mechanically ported by port.py */
void pp_sign_extend_call(u32 value, u32 data, s32 index, u32 flags)
{
    {
        ((s32)pp_call_i(0x8008E26Cu, "iiii", "func_8008E26C", 4, pp_ai((u32)(value)), pp_ai((u32)(data)), pp_ai((u32)(((s16)(index)))), pp_ai((u32)(flags))));
    }
}

PPRet pp_thunk_sign_extend_call(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_sign_extend_call((u32)a[0].v.i, (u32)a[1].v.i, (s32)a[2].v.i, (u32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_sign_extend_call = { "sign_extend_call", 0x8008E398u, "iiii", 'v', 32, pp_thunk_sign_extend_call, 'g' };
