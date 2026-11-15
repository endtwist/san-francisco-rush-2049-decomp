/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : object_process_thunk
 *   ROM addr : 0x800A7DF0   size: 32 bytes   image: game (0x80086A50)
 *   subsystem: objects
 *   source   : SFRush2049-decomp/src/blob/object_process_thunk.c (byte-matched; lock src/blob/object_process_thunk.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/object_process_thunk.c (see docs/058). */
#include "pp_rt.h"

void pp_object_process_thunk(void);

/* object_process_thunk @ 0x800A7DF0: mechanically ported by port.py */
void pp_object_process_thunk(void)
{
    {
        pp_call_v(0x800A5B3Cu, "", "func_800A5B3C", 0);
    }
}

PPRet pp_thunk_object_process_thunk(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_object_process_thunk();
    return r;
}
const PPPortInfo pp_info_object_process_thunk = { "object_process_thunk", 0x800A7DF0u, "", 'v', 32, pp_thunk_object_process_thunk, 'g' };
