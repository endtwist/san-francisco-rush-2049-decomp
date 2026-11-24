/*
 * dataRemoveSampleReference — MusyX: drops a reference on a sample.
 *
 * Looks for `id` in every registered sample directory and decrements its
 * reference count. If no sample in that directory is referenced any
 * more, the directory itself is removed with pp_dataRemoveSDir(). Returns 1 if
 * the id was found, 0 otherwise.
 *
 * ROM: 0x800163A8 (296 bytes)
 */
#include "native/types.h"
#include "musyx_native.h"
#include "musyx.h"



s32 pp_dataRemoveSampleReference(u16 id)
{
    SampleRecord *resource;
    s32 used;
    s32 found;
    u32 i;
    MX_CHECK_COUNT(data_sample_registry.sample_dir_count, sample_dir_table);
    found = 0;
    for (i = 0; i < (u32)data_sample_registry.sample_dir_count; i++) {
        used = 0;
        for (resource = sample_dir_table[i].records; resource->identifier != 0xFFFF; resource++) {
            if (resource->identifier == id) {
                found = 1;
                resource->references = (u16)(resource->references - 1);
            }
            if (resource->references != 0) {
                used = 1;
            }
        }
        if (found) {
            if (!used) {
                pp_dataRemoveSDir(sample_dir_table[i].records);
            }
            return 1;
        }
    }
    return 0;
}
