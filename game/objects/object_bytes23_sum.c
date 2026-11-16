/* wave-2 port (tools/port2/world/gen.py; transform port.py 1.1 (d2313233b2)).
 *   function : object_bytes23_sum   ROM addr : 0x800B7128   size: 72 bytes
 *   source   : src/blob/groups/codex_sound_channel_extra/group.c (NOT byte-matched; accepted on ROM-vs-C oracle identity)
 * Hand fixes go in gamecore/wave2/world/overrides/object_bytes23_sum.c. */
#include "pp_rt.h"

s16 pp_object_bytes23_sum(void);

/* object_bytes23_sum @ 0x800B7128: mechanically ported by port.py */
s16 pp_object_bytes23_sum(void)
{
    {
        u8 first;
        (first = (u8)(((u8)pp_call_i(0x800B3F00u, "", "object_type_byte2_get", 0))));
        return ((s16)(((((s32)(first)) + ((s32)(((u8)pp_call_i(0x800B3F28u, "", "object_type_byte3_get", 0))))))));
    }
}

PPRet pp_thunk_object_bytes23_sum(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_object_bytes23_sum();
    return r;
}
const PPPortInfo pp_info_object_bytes23_sum = { "object_bytes23_sum", 0x800B7128u, "", 'i', 16, pp_thunk_object_bytes23_sum, 'g' };
