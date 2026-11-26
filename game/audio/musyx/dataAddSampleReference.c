/*
 * dataAddSampleReference — MusyX: takes a reference on a sample and loads it
 * on first use.
 *
 * Finds the registered sample directory (sample_dir_table) whose record
 * array is `records`, then walks that array (records of SDIR_RECORD_SIZE bytes, ended by
 * id 0xFFFF) for `id`. On the sample's first reference its data address is set
 * to the directory's base plus the record's offset. The reference count is then
 * incremented. Always returns 1.
 *
 * ROM: 0x800162AC (252 bytes)
 */
#include "native/types.h"
#include "musyx_native.h"
#include "musyx.h"

s32 pp_dataAddSampleReference(u16 id, u8 *records)
{
    u32 index;
    MX_CHECK_COUNT(data_sample_registry.sample_dir_count, sample_dir_table);
    for (index = 0; index < (u32)data_sample_registry.sample_dir_count && sample_dir_table[index].records != records; ++index) {}
    while (sdir_id(records) != 0xFFFF) {
        if (sdir_id(records) == id) {
            if (sdir_references(records) == 0) {
                sdir_data_set(records, sample_dir_table[index].base + sdir_offset(records));
            }
            sdir_references_set(records, (u16)(sdir_references(records) + 1));
            break;
        }
        records += SDIR_RECORD_SIZE;
    }
    return 1;
}
