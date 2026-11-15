/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : replay_update_dual
 *   ROM addr : 0x800E2A3C   size: 40 bytes   image: game (0x80086A50)
 *   subsystem: modes
 *   source   : SFRush2049-decomp/src/blob/replay_update_dual.c (byte-matched; lock src/blob/replay_update_dual.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/replay_update_dual.c (see docs/058). */
#include "pp_rt.h"

void pp_replay_update_dual(u32 arg0);

/* replay_update_dual @ 0x800E2A3C: mechanically ported by port.py */
void pp_replay_update_dual(u32 arg0)
{
    {
        pp_call_v(0x800E23A4u, "i", "func_800E23A4", 1, pp_ai((u32)(arg0)));
        pp_call_v(0x800E1C30u, "i", "func_800E1C30", 1, pp_ai((u32)(arg0)));
    }
}

PPRet pp_thunk_replay_update_dual(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_replay_update_dual((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_replay_update_dual = { "replay_update_dual", 0x800E2A3Cu, "i", 'v', 32, pp_thunk_replay_update_dual, 'g' };
