/*
 * dataAddSampleReference — MusyX: takes a reference on a sample and loads it
 * on first use.
 *
 * Finds the registered sample directory (table at 0x800385A8) whose record
 * array is `records`, then walks that array (28-byte records, ended by id
 * 0xFFFF) for `id`. On the sample's first reference its data address is set
 * to the directory's base plus the record offset and hwSaveSample() is
 * called to hand it to the hardware layer. The reference count is then
 * incremented. Always returns 1.
 *
 * ROM: 0x800162AC (252 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"
#include "rom_calls.h"

s32 pp_dataAddSampleReference(u16 id, SampleRecord *records);

s32 pp_dataAddSampleReference(u16 id, SampleRecord *records)
{
    u32 index;
    assert(data_registry_800385A0.sample_dir_count >= 0 && data_registry_800385A0.sample_dir_count <= MX_COUNT(arr_800385A8));
    for (index = 0; index < (u32)data_registry_800385A0.sample_dir_count && arr_800385A8[index].records != MX_ADDR(records); ++index) {}
    while (records->identifier != 65535) {
        if (records->identifier == id) {
            if (records->references == 0) {
                records->data = arr_800385A8[index].base + records->offset * 1u;
                hwSaveSample(MX_STACK_SLOT, MX_ADDR(&records->data));
            }
            records->references = (u16)(records->references + 1);
            break;
        }
        records++;
    }
    return 1;
}

PPRet pp_thunk_dataAddSampleReference(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_dataAddSampleReference((u16)a[0].v.i, (SampleRecord *)nat_ptr(a[1].v.i));
    return r;
}
const PPPortInfo pp_info_dataAddSampleReference = { "dataAddSampleReference", 0x800162ACu, "ii", 'i', 32, pp_thunk_dataAddSampleReference, 'g' };
