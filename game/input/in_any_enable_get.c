/*
 * in_any_enable_get — reads the per-port "contributes to the ANY pad words" enable.
 *
 * With a port number returns the s8 at 0x80149B64 + port. With -1 returns 1 only if all four ports' flags are set,
 * otherwise 0.
 *
 * ROM: 0x800DDF28 (132 bytes)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"

s8 in_any_enable_get(s32 port);

s8 in_any_enable_get(s32 port)
{
    s32 i;
    if (port == -1) {
        for (i = 0; i < 4; i++) {
            if (or_enable[i].enabled == 0) {
                return 0;
            }
        }
        return 1;
    }
    return or_enable[NAT_IDX(port, 4)].enabled;
}

PPRet pp_thunk_in_any_enable_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)(s32)in_any_enable_get((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_in_any_enable_get = { "in_any_enable_get", 0x800DDF28u, "i", 'i', 8, pp_thunk_in_any_enable_get, 'g' };
