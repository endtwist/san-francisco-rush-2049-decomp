/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : set_catchup
 *   ROM addr : 0x800A2CE4   size: 40 bytes   image: game (0x80086A50)
 *   subsystem: render
 *   source   : SFRush2049-decomp/src/blob/set_catchup.c (byte-matched; lock src/blob/set_catchup.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/set_catchup.c (see docs/058). */
#include "pp_rt.h"

void pp_set_catchup(u32 arg0);

/* set_catchup @ 0x800A2CE4: mechanically ported by port.py */
void pp_set_catchup(u32 arg0)
{
    {
        pp_call_v(0x800A2990u, "iii", "drone_set_catchup", 3, pp_ai((u32)(arg0)), pp_ai((u32)(0)), pp_ai((u32)(pp_ld_s32(((u32)((((u32)(((u32)(pp_ld_u32(arg0)))) + (u32)((64)) * 1u))))))));
    }
}

PPRet pp_thunk_set_catchup(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_set_catchup((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_set_catchup = { "set_catchup", 0x800A2CE4u, "i", 'v', 32, pp_thunk_set_catchup, 'g' };
