/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : resource_process_thunk
 *   ROM addr : 0x80098554   size: 32 bytes   image: game (0x80086A50)
 *   subsystem: memory_res
 *   source   : SFRush2049-decomp/src/blob/resource_process_thunk.c (byte-matched; lock src/blob/resource_process_thunk.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/resource_process_thunk.c (see docs/058). */
#include "pp_rt.h"

void pp_resource_process_thunk(void);

/* resource_process_thunk @ 0x80098554: mechanically ported by port.py */
void pp_resource_process_thunk(void)
{
    {
        pp_call_v(0x80097CA0u, "", "camera_transform", 0);
    }
}

PPRet pp_thunk_resource_process_thunk(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_resource_process_thunk();
    return r;
}
const PPPortInfo pp_info_resource_process_thunk = { "resource_process_thunk", 0x80098554u, "", 'v', 32, pp_thunk_resource_process_thunk, 'g' };
