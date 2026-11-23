/*
 * dataRemoveSDir — MusyX: unregisters a sample directory.
 *
 * Finds the directory by its record pointer in sample_dir_table and
 * removes it by shifting the later ones down, under the engine lock. Returns
 * 1 if removed, 0 if it was not registered.
 *
 * ROM: 0x800161A0 (268 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"
#include "rom_calls.h"
void pp_hwEnableIrq(void);
void pp_hwDisableIrq(void);

s32 pp_dataRemoveSDir(SampleRecord *records);

s32 pp_dataRemoveSDir(SampleRecord *records)
{
    s32 index;
    s32 following;
    assert(data_sample_registry.sample_dir_count <= MX_COUNT(sample_dir_table));
    for (index = 0; index < data_sample_registry.sample_dir_count && sample_dir_table[index].records != records; ++index) {}
    if (index != data_sample_registry.sample_dir_count) {
        pp_hwDisableIrq();
        for (following = index + 1; following < data_sample_registry.sample_dir_count; ++following) {
            sample_dir_table[following - 1] = sample_dir_table[following];
        }
        data_sample_registry.sample_dir_count = data_sample_registry.sample_dir_count - 1;
        pp_hwEnableIrq();
        return 1;
    }
    return 0;
}
