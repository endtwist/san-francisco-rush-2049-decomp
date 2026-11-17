/*
 * view_records_reset_all — resets the four view records.
 *
 * Calls view_record_reset with masks 1, 2, 4 and 8 and then
 * view_records_update.
 *
 * ROM: 0x800B82C8 (164 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"

void pp_view_records_reset_all(void);

/* view_records_reset_all @ 0x800B82C8 */
void pp_view_records_reset_all(void)
{
    {
        s16 var_a0;
        s32 var_v0;
        s32 var_v1;
        s32 var_s0;
        var_s0 = 0;
        do
            {
                if (var_s0 == 0)
                    {
                        var_a0 = 1;
                    }
                else
                    {
                        if (var_s0 == 1)
                            {
                                var_v0 = 2;
                            }
                        else
                            {
                                if (var_s0 == 2)
                                    {
                                        var_v1 = 4;
                                    }
                                else
                                    {
                                        var_v1 = 8;
                                    }
                                var_v0 = var_v1;
                            }
                        var_a0 = (s16)var_v0;
                    }
                view_record_reset(var_a0);
                var_s0 = var_s0 + 1;
            }
        while (var_s0 != 4);
        view_records_update();
    }
}

PPRet pp_thunk_view_records_reset_all(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_view_records_reset_all();
    return r;
}
const PPPortInfo pp_info_view_records_reset_all = { "view_records_reset_all", 0x800B82C8u, "", 'v', 32, pp_thunk_view_records_reset_all, 'g' };
