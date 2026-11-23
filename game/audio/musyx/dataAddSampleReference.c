/*
 * dataAddSampleReference — MusyX: takes a reference on a sample and loads it
 * on first use.
 *
 * Finds the registered sample directory (sample_dir_table) whose record
 * array is `records`, then walks that array (SampleRecord entries, ended by
 * id 0xFFFF) for `id`. On the sample's first reference its data address is set
 * to the directory's base plus the record's offset and hwSaveSample() is
 * called to hand it to the hardware layer. The reference count is then
 * incremented. Always returns 1.
 *
 * ROM: 0x800162AC (252 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"

void pp_hwSaveSample(const void *descriptor, const void *data);
s32 pp_dataAddSampleReference(u16 id, SampleRecord *records);

s32 pp_dataAddSampleReference(u16 id, SampleRecord *records)
{
    u32 index;
    MX_CHECK_COUNT(data_sample_registry.sample_dir_count, sample_dir_table);
    for (index = 0; index < (u32)data_sample_registry.sample_dir_count && sample_dir_table[index].records != records; ++index) {}
    while (records->identifier != 65535) {
        if (records->identifier == id) {
            if (records->references == 0) {
                records->data = sample_dir_table[index].base + records->offset * 1u;
                pp_hwSaveSample(NULL, &records->data);
            }
            records->references = (u16)(records->references + 1);
            break;
        }
        records++;
    }
    return 1;
}
