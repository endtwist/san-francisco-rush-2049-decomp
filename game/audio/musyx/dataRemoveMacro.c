/*
 * dataRemoveMacro — MusyX: drops a reference on a SoundMacro.
 *
 * Under the engine lock, finds the macro in its 64-id range and decrements
 * its reference count. At 0 the entry is removed from the macro table
 * (0x8003E228), every later range's `first` moves down by one, and the range
 * and table counts shrink. Always returns 0, whether or not anything was
 * removed.
 *
 * ROM: 0x80016998 (608 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"
#include "rom_calls.h"
void pp_hwEnableIrq(void);
void pp_hwDisableIrq(void);

s32 pp_dataRemoveMacro(u16 id);

s32 pp_dataRemoveMacro(u16 id)
{
    ResourceRange *range;
    arr_8003E228_t *entry;
    s32 first;
    s32 i;
    s32 j;
    MX_CHECK_COUNT(data_registry.macro_count, arr_8003E228);
    pp_hwDisableIrq();
    MX_CHECK(id >> 6, macro_ranges);
    range = &macro_ranges[id >> 6];
    if (range->count != 0) {
        first = range->first;
        for (i = 0; i < range->count && arr_8003E228[first + i].id != id; ++i) {}
        if (i < range->count) {
            entry = &arr_8003E228[first + i];
            entry->references = (u16)(entry->references - 1);
            if (entry->references == 0) {
                for (j = first + i + 1; j < data_registry.macro_count; ++j) {
                    arr_8003E228[j - 1] = arr_8003E228[j];
                }
                for (i = 0; i < MX_COUNT(macro_ranges); ++i) {
                    if (first < macro_ranges[i].first) {
                        macro_ranges[i].first = (u16)(macro_ranges[i].first - 1);
                    }
                }
                range->count = (u16)(range->count - 1);
                data_registry.macro_count = data_registry.macro_count - 1;
            }
        }
    }
    pp_hwEnableIrq();
    return 0;
}

PPRet pp_thunk_dataRemoveMacro(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_dataRemoveMacro((u16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_dataRemoveMacro = { "dataRemoveMacro", 0x80016998u, "i", 'i', 32, pp_thunk_dataRemoveMacro, 'g' };
