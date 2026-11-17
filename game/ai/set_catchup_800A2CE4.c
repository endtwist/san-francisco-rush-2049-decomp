/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : set_catchup
 *   ROM addr : 0x800A2CE4   size: 40 bytes   image: game (0x80086A50)
 *   subsystem: render
 *   source   : SFRush2049-decomp/src/blob/set_catchup.c (byte-matched; lock src/blob/set_catchup.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/ai/set_catchup_800A2CE4.c (see docs/058). */
#include "pp_rt.h"

void pp_set_catchup_800A2CE4(u32 arg0);

/* set_catchup @ 0x800A2CE4: mechanically ported by port.py */
void pp_set_catchup_800A2CE4(u32 arg0)
{
    {
        pp_call_v(0x800A2990u, "iii", "pak_note_load", 3, pp_ai(arg0), pp_ai(0), pp_ai((u32)pp_ld_s32(pp_ld_u32(arg0) + 64 * 1u)));
    }
}

PPRet pp_thunk_set_catchup_800A2CE4(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_set_catchup_800A2CE4(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_set_catchup_800A2CE4 = { "set_catchup_800A2CE4", 0x800A2CE4u, "i", 'v', 32, pp_thunk_set_catchup_800A2CE4, 'g' };
