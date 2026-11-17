/*
 * mainui_column_enabled — says whether a main-menu column is shown.
 *
 * Returns 0 for column 8 and 1 for every other column.
 *
 * ROM: 0x800D8154 (24 bytes)
 */
#include "pp_rt.h"

s32 pp_mainui_column_enabled(s32 arg0);


s32 pp_mainui_column_enabled(s32 arg0)
{
    {
        s32 var_v1;
        var_v1 = 1;
        if (arg0 == 8)
            {
                var_v1 = 0;
            }
        return var_v1;
    }
}

PPRet pp_thunk_mainui_column_enabled(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_mainui_column_enabled((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_mainui_column_enabled = { "mainui_column_enabled", 0x800D8154u, "i", 'i', 32, pp_thunk_mainui_column_enabled, 'g' };
