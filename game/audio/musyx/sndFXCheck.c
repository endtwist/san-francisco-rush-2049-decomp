/*
 * sndFXCheck — MusyX API: returns the voice id if it still refers to a live
 * voice (vidGetInternalId() finds it), else 0xFFFFFFFF.
 *
 * ROM: 0x800201D0 (48 bytes)
 */
#include "pp_rt.h"

u32 pp_sndFXCheck(u32 value);

u32 pp_sndFXCheck(u32 value)
{
    {
        if ((s32)pp_call_i(0x8001EDF4u, "i", "vidGetInternalId", 1, pp_ai(value)) != -1)
            {
                return value;
            }
        return 4294967295u;
    }
}

PPRet pp_thunk_sndFXCheck(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_sndFXCheck(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_sndFXCheck = { "sndFXCheck", 0x800201D0u, "i", 'i', 32, pp_thunk_sndFXCheck, 'g' };
