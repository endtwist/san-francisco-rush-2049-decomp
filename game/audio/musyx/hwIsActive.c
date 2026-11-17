/*
 * hwIsActive — MusyX hardware layer: returns whether voice `index` is
 * active.
 *
 * ROM: 0x8001467C (48 bytes)
 */
#include "pp_rt.h"

u8 pp_hwIsActive(s32 index);

u8 pp_hwIsActive(s32 index)
{
    {
        return (u8)(pp_ld_u8(pp_ld_u32(0x80038294u) + (u32)index * 104u + 0 /*AudioSlot.active*/) != 0);
    }
}

PPRet pp_thunk_hwIsActive(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_hwIsActive((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_hwIsActive = { "hwIsActive", 0x8001467Cu, "i", 'i', 8, pp_thunk_hwIsActive, 'g' };
