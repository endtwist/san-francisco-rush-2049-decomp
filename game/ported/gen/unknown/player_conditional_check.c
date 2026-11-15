/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : player_conditional_check
 *   ROM addr : 0x800D54E0   size: 68 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/player_conditional_check.c (byte-matched; lock src/blob/player_conditional_check.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/player_conditional_check.c (see docs/058). */
#include "pp_rt.h"

void pp_player_conditional_check(u32 arg0, s32 arg1);

/* player_conditional_check @ 0x800D54E0: mechanically ported by port.py */
void pp_player_conditional_check(u32 arg0, s32 arg1)
{
    {
        if ((arg1 != 0))
            {
                pp_call_v(0x800BF024u, "i", "results_screen_update", 1, pp_ai((u32)(pp_ld_s32(arg0))));
            }
        else
            {
                pp_call_v(0x80091C04u, "i", "scheduler_recv", 1, pp_ai((u32)(pp_ld_s32(arg0))));
            }
        pp_call_v(0x800D54BCu, "i", "player_conditional_call", 1, pp_ai((u32)(((u32)(arg0)))));
    }
}

PPRet pp_thunk_player_conditional_check(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_player_conditional_check((u32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_player_conditional_check = { "player_conditional_check", 0x800D54E0u, "ii", 'v', 32, pp_thunk_player_conditional_check, 'g' };
