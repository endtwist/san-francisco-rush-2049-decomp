/*
 * hwIsActive — MusyX hardware layer: returns whether voice `index` is
 * active.
 *
 * ROM: 0x8001467C (48 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"
#include "rom_calls.h"

u8 pp_hwIsActive(s32 index);

u8 pp_hwIsActive(s32 index)
{
    return (u8)(MX_VOICE(index)->active != 0);
}

PPRet pp_thunk_hwIsActive(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_hwIsActive((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_hwIsActive = { "hwIsActive", 0x8001467Cu, "i", 'i', 8, pp_thunk_hwIsActive, 'g' };
