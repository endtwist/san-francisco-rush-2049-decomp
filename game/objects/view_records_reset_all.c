/*
 * view_records_reset_all — resets the four view records.
 *
 * Calls view_record_reset with masks 1, 2, 4 and 8 and then
 * view_records_update.
 *
 * ROM: 0x800B82C8 (164 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
void pp_view_records_update(void);
void pp_view_record_reset(s16 arg0);

void pp_view_records_reset_all(void);

void pp_view_records_reset_all(void)
{
    s32 k;

    for (k = 0; k < 4; k++)
        pp_view_record_reset((s16)(1 << k));
    pp_view_records_update();
}

PPRet pp_thunk_view_records_reset_all(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_view_records_reset_all();
    return r;
}
const PPPortInfo pp_info_view_records_reset_all = { "view_records_reset_all", 0x800B82C8u, "", 'v', 32, pp_thunk_view_records_reset_all, 'g' };
