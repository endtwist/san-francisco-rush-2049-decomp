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
#include "state.h"
#include "rom_calls.h"

s32 pp_dataRemoveSDir(u32 records);

s32 pp_dataRemoveSDir(u32 records)
{
    {
        s32 index;
        s32 following;
        for (index = 0; index < LD(data_registry.sample_dir_count) && LD(arr_800385A8, index, records) != records; ++index)
            {
            }
        if (index != LD(data_registry.sample_dir_count))
            {
                hwDisableIrq();
                for (following = index + 1; following < LD(data_registry.sample_dir_count); ++following)
                    {
                        pp_copy(0x800385A8u + (u32)(following - 1) * 12u, 0x800385A8u + (u32)following * 12u, 12u);
                    }
                ST(data_registry.sample_dir_count, LD(data_registry.sample_dir_count) - 1);
                hwEnableIrq();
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
