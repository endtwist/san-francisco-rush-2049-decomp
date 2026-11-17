/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : res_debug_hook
 *   ROM addr : 0x80096288   size: 16 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/groups/slot_sound/group.c (byte-matched; lock src/blob/groups/slot_sound/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/memory/res_debug_hook.c (see docs/058). */
#include "pp_rt.h"

void pp_res_debug_hook(s32 arg0, s32 arg1, s32 arg2);

/* res_debug_hook @ 0x80096288: mechanically ported by port.py */
void pp_res_debug_hook(s32 arg0, s32 arg1, s32 arg2)
{
    {
        s32 t;
        if (arg0)
            {
            }
        if (arg1)
            {
            }
        t = !arg2;
        if (arg2 != 0)
            {
                if (t)
                    {
                    }
                if (t)
                    {
                    }
            }
        if (t)
            {
            }
        /* if (0) block dropped */
    }
}

PPRet pp_thunk_res_debug_hook(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_res_debug_hook((s32)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_res_debug_hook = { "res_debug_hook", 0x80096288u, "iii", 'v', 32, pp_thunk_res_debug_hook, 'g' };
