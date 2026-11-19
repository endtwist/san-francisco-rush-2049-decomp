/*
 * pak_enabled_get — returns the "enabled" byte of a controller's pak record.
 *
 * Reads byte +1 of the 772-byte record for port arg0 at 0x80144030.
 *
 * ROM: 0x800A1A3C (36 bytes)
 * Native: the record of a port is paks[port] (four ports); a port outside 0 to 3 returns 0 (audit rule PTR_ARITH: the bound is tested first;
 * the original read whatever lay after the table).
 */
#include "pp_rt.h"
#include "native/types.h"

s8 pp_pak_enabled_get(s32 port);

s8 pp_pak_enabled_get(s32 port)
{
    if (((u32)port >> 2) != 0) {   /* the four ports are 0 to 3 */
        return 0;
    }
    return paks[port].enabled;
}

PPRet pp_thunk_pak_enabled_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_pak_enabled_get((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_pak_enabled_get = { "pak_enabled_get", 0x800A1A3Cu, "i", 'i', 8, pp_thunk_pak_enabled_get, 'g' };
