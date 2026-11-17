/*
 * hwGlobalActivity — MusyX hardware layer: always returns 0; the N64 build
 * has no global hardware activity to report.
 *
 * ROM: 0x800146AC (8 bytes)
 */
#include "pp_rt.h"

s32 pp_hwGlobalActivity(void);

s32 pp_hwGlobalActivity(void)
{
    {
        return 0;
    }
}

PPRet pp_thunk_hwGlobalActivity(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_hwGlobalActivity();
    return r;
}
const PPPortInfo pp_info_hwGlobalActivity = { "hwGlobalActivity", 0x800146ACu, "", 'i', 32, pp_thunk_hwGlobalActivity, 'g' };
