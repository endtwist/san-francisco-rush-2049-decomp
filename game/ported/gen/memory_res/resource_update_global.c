/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : resource_update_global
 *   ROM addr : 0x800A4B48   size: 36 bytes   image: game (0x80086A50)
 *   subsystem: memory_res
 *   source   : SFRush2049-decomp/src/blob/resource_update_global.c (byte-matched; lock src/blob/resource_update_global.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/resource_update_global.c (see docs/058). */
#include "pp_rt.h"

void pp_resource_update_global(void);

/* resource_update_global @ 0x800A4B48: mechanically ported by port.py */
void pp_resource_update_global(void)
{
    {
        pp_call_v(0x80096238u, "i", "func_80096238", 1, pp_ai((u32)(pp_ld_s32(0x80151A6Cu))));
    }
}

PPRet pp_thunk_resource_update_global(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_resource_update_global();
    return r;
}
const PPPortInfo pp_info_resource_update_global = { "resource_update_global", 0x800A4B48u, "", 'v', 32, pp_thunk_resource_update_global, 'g' };
