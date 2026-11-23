/*
 * pak_is_disabled — true when a port's pak record is not enabled.
 *
 * A port outside 0 to 3 counts as disabled.
 *
 * ROM: 0x8008A6A4 (44 bytes)
 */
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
