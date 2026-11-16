/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : resource_type_select
 *   ROM addr : 0x800B5FC4   size: 80 bytes   image: game (0x80086A50)
 *   subsystem: frontend
 *   source   : SFRush2049-decomp/src/blob/resource_type_select.c (byte-matched; lock src/blob/resource_type_select.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/resource_type_select.c (see docs/058). */
#include "pp_rt.h"

void pp_resource_type_select(s32 arg0);

/* resource_type_select @ 0x800B5FC4: mechanically ported by port.py */
void pp_resource_type_select(s32 arg0)
{
    {
        s32 type;
        (type = (s32)((((arg0 & 1)) ? 46 : ((((arg0 & 2)) ? 37 : 38)))));
        ((s32)pp_call_i(0x80092360u, "iiii", "entity_flags_apply", 4, pp_ai((u32)(type)), pp_ai((u32)(0)), pp_ai((u32)(1)), pp_ai((u32)(((u8)(0u))))));
    }
}

PPRet pp_thunk_resource_type_select(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_resource_type_select((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_resource_type_select = { "resource_type_select", 0x800B5FC4u, "i", 'v', 32, pp_thunk_resource_type_select, 'g' };
