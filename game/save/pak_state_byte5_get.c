/*
 * pak_state_byte5_get — returns byte 5 of a port's pak record.
 *
 * pak_poll sets that byte when the error callback answers with its first
 * result flag and clears it when the pak is removed; pak_state_reset
 * keeps it across a reset.
 *
 * ROM: 0x800A35F8 (36 bytes)
 */
#include "pp_rt.h"

s8 pp_pak_state_byte5_get(s32 arg0);

s8 pp_pak_state_byte5_get(s32 arg0)
{
    {
        return pp_ld_s8((u32)(arg0 * 772) + 2148794368u + 16437 * 1u);
    }
}

PPRet pp_thunk_pak_state_byte5_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_pak_state_byte5_get((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_pak_state_byte5_get = { "pak_state_byte5_get", 0x800A35F8u, "i", 'i', 8, pp_thunk_pak_state_byte5_get, 'g' };
