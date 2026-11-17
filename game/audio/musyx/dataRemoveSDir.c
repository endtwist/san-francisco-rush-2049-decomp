/*
 * dataRemoveSDir — MusyX: unregisters a sample directory.
 *
 * Finds the directory by its record pointer in the table at 0x800385A8 and
 * removes it by shifting the later ones down, under the engine lock. Returns
 * 1 if removed, 0 if it was not registered.
 *
 * ROM: 0x800161A0 (268 bytes)
 */
#include "pp_rt.h"

s32 pp_dataRemoveSDir(u32 records);

s32 pp_dataRemoveSDir(u32 records)
{
    {
        s32 index;
        s32 following;
        for (index = 0; index < pp_ld_s32(0x800385A0u) && pp_ld_u32(0x800385A8u + (u32)index * 12u + 0 /*RegisteredSamples.records*/) != records; ++index)
            {
            }
        if (index != pp_ld_s32(0x800385A0u))
            {
                pp_call_v(0x80014594u, "", "hwDisableIrq", 0);
                for (following = index + 1; following < pp_ld_s32(0x800385A0u); ++following)
                    {
                        pp_copy(0x800385A8u + (u32)(following - 1) * 12u, 0x800385A8u + (u32)following * 12u, 12u);
                    }
                pp_st_s32(0x800385A0u, pp_ld_s32(0x800385A0u) - 1);
                pp_call_v(0x800145DCu, "", "hwEnableIrq", 0);
                return 1;
            }
        return 0;
    }
}

PPRet pp_thunk_dataRemoveSDir(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_dataRemoveSDir(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_dataRemoveSDir = { "dataRemoveSDir", 0x800161A0u, "i", 'i', 32, pp_thunk_dataRemoveSDir, 'g' };
