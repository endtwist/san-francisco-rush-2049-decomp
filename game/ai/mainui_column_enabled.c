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
