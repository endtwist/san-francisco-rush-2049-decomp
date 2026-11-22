/*
 * sndFXCheck — MusyX API: returns the voice id if it still refers to a live
 * voice (pp_vidGetInternalId() finds it), else 0xFFFFFFFF.
 *
 * ROM: 0x800201D0 (48 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
#include "musyx_native.h"
s32 pp_vidGetInternalId(u32 key);

u32 pp_sndFXCheck(u32 value);

u32 pp_sndFXCheck(u32 value)
{
    if (pp_vidGetInternalId(value) != -1) {
        return value;
    }
    return 4294967295u;
}

PPRet pp_thunk_sndFXCheck(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_sndFXCheck(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_sndFXCheck = { "sndFXCheck", 0x800201D0u, "i", 'i', 32, pp_thunk_sndFXCheck, 'g' };
