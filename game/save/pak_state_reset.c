/* wave-2 port (tools/port2/world/gen.py; transform port.py 1.1 (d2313233b2)).
 *   function : pak_state_reset   ROM addr : 0x800A3724   size: 88 bytes
 *   source   : cloud/work/ipa-groups/codex_controller_all_entries_b131/group.c (NOT byte-matched; accepted on ROM-vs-C oracle identity)
 * Hand fixes go in game/save/pak_state_reset.c. */
#include "pp_rt.h"

void pp_pak_state_reset(u8 port);

/* pak_state_reset @ 0x800A3724: mechanically ported by port.py */
void pp_pak_state_reset(u8 port)
{
    {
        u32 controller = 0x80144030u + port * 772u;
        s8 saved = pp_ld_s8(controller + 5 /*Controller.saved*/);
        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai(controller), pp_ai(0), pp_ai(772u));
        pp_st_s8(controller + 5 /*Controller.saved*/, saved);
    }
}

PPRet pp_thunk_pak_state_reset(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_pak_state_reset((u8)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_pak_state_reset = { "pak_state_reset", 0x800A3724u, "i", 'v', 32, pp_thunk_pak_state_reset, 'g' };
