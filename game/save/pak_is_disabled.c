/*
 * pak_is_disabled — true when a port's pak record is not enabled.
 *
 * Returns 1 when byte +1 of the 772-byte record for port arg0 is zero.
 *
 * ROM: 0x8008A6A4 (44 bytes)
 * Native: paks[port].enabled; a port outside 0 to 3 counts as disabled (the original read whatever lay after the table).
 */
#include "pp_rt.h"
#include "native/types.h"

s32 pp_pak_is_disabled(s32 port);

s32 pp_pak_is_disabled(s32 port)
{
    if (((u32)port >> 2) != 0) {   /* the four ports are 0 to 3 */
        return 1;
    }
    return paks[port].enabled == 0;
}

PPRet pp_thunk_pak_is_disabled(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_pak_is_disabled((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_pak_is_disabled = { "pak_is_disabled", 0x8008A6A4u, "i", 'i', 32, pp_thunk_pak_is_disabled, 'g' };
