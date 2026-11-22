/*
 * dataRemoveSampleReference — MusyX: drops a reference on a sample.
 *
 * Looks for `id` in every registered sample directory and decrements its
 * reference count; at 0 it calls hwRemoveSample() with the sample's
 * descriptor and offset. If no sample in that directory is referenced any
 * more, the directory itself is removed with pp_dataRemoveSDir(). Returns 1 if
 * the id was found, 0 otherwise.
 *
 * ROM: 0x800163A8 (296 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"

void pp_hwRemoveSample(const void *descriptor, const void *data);
s32 pp_dataRemoveSDir(u32 records);

s32 pp_dataRemoveSampleReference(u16 id);

s32 pp_dataRemoveSampleReference(u16 id)
{
    SampleRecord *resource;
    s32 used;
    s32 found;
    u32 i;
    MX_CHECK_COUNT(data_registry_800385A0.sample_dir_count, arr_800385A8);
    found = 0;
    for (i = 0; i < (u32)data_registry_800385A0.sample_dir_count; i++) {
        used = 0;
        for (resource = MX_PTR(SampleRecord, arr_800385A8[i].records); resource->identifier != 65535; resource++) {
            if (resource->identifier == id) {
                found = 1;
                resource->references = (u16)(resource->references - 1);
                if (resource->references == 0) {
                    pp_hwRemoveSample(&resource->frequency, NULL);   /* the hardware layer keeps no sample state: the call has no effect */
                }
            }
            if (resource->references != 0) {
                used = 1;
            }
        }
        if (found) {
            if (!used) {
                pp_dataRemoveSDir(arr_800385A8[i].records);
            }
            return 1;
        }
    }
    return 0;
}

PPRet pp_thunk_dataRemoveSampleReference(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_dataRemoveSampleReference((u16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_dataRemoveSampleReference = { "dataRemoveSampleReference", 0x800163A8u, "i", 'i', 32, pp_thunk_dataRemoveSampleReference, 'g' };
