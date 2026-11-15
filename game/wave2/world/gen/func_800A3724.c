/* wave-2 port (tools/port2/world/gen.py; transform port.py 1.1 (d2313233b2)).
 *   function : func_800A3724   ROM addr : 0x800A3724   size: 88 bytes
 *   source   : cloud/work/ipa-groups/codex_controller_all_entries_b131/group.c (NOT byte-matched; accepted on ROM-vs-C oracle identity)
 * Hand fixes go in gamecore/wave2/world/overrides/func_800A3724.c. */
#include "pp_rt.h"

void pp_func_800A3724(u8 port);

/* func_800A3724 @ 0x800A3724: mechanically ported by port.py */
void pp_func_800A3724(u8 port)
{
    {
        u32 controller = (u32)((0x80144030u + (u32)(port) * 772u));
        s8 saved = (s8)(pp_ld_s8((controller + 5 /*Controller.saved*/)));
        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai((u32)(((u32)(controller)))), pp_ai((u32)(0)), pp_ai((u32)(772u)));
        pp_st_s8((controller + 5 /*Controller.saved*/), saved);
    }
}

PPRet pp_thunk_func_800A3724(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800A3724((u8)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800A3724 = { "func_800A3724", 0x800A3724u, "i", 'v', 32, pp_thunk_func_800A3724, 'g' };
