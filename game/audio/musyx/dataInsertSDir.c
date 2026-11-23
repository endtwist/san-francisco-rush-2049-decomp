/*
 * dataInsertSDir — MusyX: registers a sample directory.
 *
 * Adds {records, base, count} to the directory table (count 0x800385A0,
 * 12-byte entries at 0x800385A8, at most 8), where count is the number of
 * 28-byte records before the 0xFFFF terminator, and clears every record's
 * reference count. Returns 1 if the directory was added or was already
 * registered, 0 if the table is full.
 *
 * ROM: 0x8001605C (324 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"
#include "rom_calls.h"
void pp_hwEnableIrq(void);
void pp_hwDisableIrq(void);

s32 pp_dataInsertSDir(SampleRecord *records, u32 base);

s32 pp_dataInsertSDir(SampleRecord *records, u32 base)
{
    s32 index;
    u16 count;
    u16 i;
    SampleRecord *entry;
    MX_CHECK_COUNT(data_sample_registry.sample_dir_count, sample_dir_table);
    for (index = 0; index < data_sample_registry.sample_dir_count && sample_dir_table[index].records != records; ++index) {}
    if (index == data_sample_registry.sample_dir_count) {
        if (data_sample_registry.sample_dir_count < 8) {
            count = 0;
            entry = records;
            while (entry->identifier != 65535) {
                ++count;
                entry++;
            }
            entry = records;
            pp_hwDisableIrq();
            sample_dir_table[data_sample_registry.sample_dir_count].records = records;
            sample_dir_table[data_sample_registry.sample_dir_count].base = base;
            sample_dir_table[data_sample_registry.sample_dir_count].count = count;
            for (i = 0; i < count; ++i) {
                entry->references = 0;
                entry++;
            }
            data_sample_registry.sample_dir_count = data_sample_registry.sample_dir_count + 1;
            pp_hwEnableIrq();
            return 1;
        }
        return 0;
    }
    return 1;
}

PPRet pp_thunk_dataInsertSDir(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_dataInsertSDir((SampleRecord *)nat_ptr(a[0].v.i), a[1].v.i);
    return r;
}
const PPPortInfo pp_info_dataInsertSDir = { "dataInsertSDir", 0x8001605Cu, "ii", 'i', 32, pp_thunk_dataInsertSDir, 'g' };
