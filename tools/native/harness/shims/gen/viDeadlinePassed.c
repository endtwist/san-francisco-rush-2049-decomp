/*
 * viDeadlinePassed — registry entry of viDeadlinePassed (the typed function is boot/boot_vi.c).
 *
 * Returns 1 when the frame deadline has been reached (the deadline of bv_deadline_set minus the scheduler's retrace count is below 1).
 * pp_viDeadlinePassed is the name the callers of other files still use; it is the same function.
 *
 * ROM: 0x800015BC  viDeadlinePassed
 */
#include "pp_registry.h"
#include "native/types.h"
#include "boot/boot_vi.h"

s32 pp_viDeadlinePassed(void);

s32 pp_viDeadlinePassed(void)
{
    return viDeadlinePassed();
}

PPRet pp_thunk_viDeadlinePassed(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)viDeadlinePassed();
    return r;
}
const PPPortInfo pp_info_viDeadlinePassed = { "viDeadlinePassed", 0x800015BCu, "", 'i', 32, pp_thunk_viDeadlinePassed, 'g' };
