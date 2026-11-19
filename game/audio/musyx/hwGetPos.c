/*
 * hwGetPos — MusyX hardware layer: returns the latched play position (voice
 * record offset 20) of voice `index`.
 *
 * ROM: 0x80014C18 (40 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"
#include "rom_calls.h"

u32 pp_hwGetPos(s32 index);

u32 pp_hwGetPos(s32 index)
{
    return MX_VOICE(index)->position14;
}

PPRet pp_thunk_hwGetPos(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_hwGetPos((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_hwGetPos = { "hwGetPos", 0x80014C18u, "i", 'i', 32, pp_thunk_hwGetPos, 'g' };
