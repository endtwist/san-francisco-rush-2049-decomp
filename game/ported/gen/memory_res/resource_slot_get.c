/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : resource_slot_get
 *   ROM addr : 0x800AC820   size: 32 bytes   image: game (0x80086A50)
 *   subsystem: memory_res
 *   source   : SFRush2049-decomp/src/blob/resource_slot_get.c (byte-matched; lock src/blob/resource_slot_get.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/resource_slot_get.c (see docs/058). */
#include "pp_rt.h"

void pp_resource_slot_get(s32 arg0);

/* resource_slot_get @ 0x800AC820: mechanically ported by port.py */
void pp_resource_slot_get(s32 arg0)
{
    {
        ((s32)pp_call_i(0x80097694u, "ii", "func_80097694", 2, pp_ai((u32)(arg0)), pp_ai((u32)(((s8)((-1)))))));
    }
}

PPRet pp_thunk_resource_slot_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_resource_slot_get((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_resource_slot_get = { "resource_slot_get", 0x800AC820u, "i", 'v', 32, pp_thunk_resource_slot_get, 'g' };
