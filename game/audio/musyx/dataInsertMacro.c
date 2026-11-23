/*
 * dataInsertMacro — MusyX: registers a SoundMacro, or takes another
 * reference on one.
 *
 * The macro table (count 0x8003DA20, 8-byte {payload, id, references}
 * entries at 0x8003E228, at most 2048) is sorted by id and indexed by the
 * 512 {count, first} ranges at 0x8003DA28, one per 64 ids. A new macro is
 * inserted at its sorted position under the engine lock, the `first` of
 * every later range is moved up by one, and the call returns 1. An id
 * already present has its reference count incremented and returns 0, as does
 * a full table.
 *
 * Native: the payload is the pointer to the macro's command bytes in the sound group (the thunk turns the address of the registry call into it).
 *
 * ROM: 0x8001671C (636 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"
#include "rom_calls.h"
void pp_hwEnableIrq(void);
void pp_hwDisableIrq(void);

s32 pp_dataInsertMacro(u16 id, const u8 *payload);

s32 pp_dataInsertMacro(u16 id, const u8 *payload)
{
    ResourceRange *range;
    arr_8003E228_t *entry;
    s32 first;
    s32 position;
    s32 i;
    s32 j;
    MX_CHECK_COUNT(data_registry.macro_count, arr_8003E228);
    pp_hwDisableIrq();
    MX_CHECK(id >> 6, macro_ranges);
    range = &macro_ranges[id >> 6];
    if (range->count == 0) {
        range->first = (u16)data_registry.macro_count;
        first = range->first;
        position = first;
    } else {
        first = range->first;
        for (i = 0; i < range->count && arr_8003E228[first + i].id < id; ++i) {}
        position = first + i;
        if (i < range->count) {
            entry = &arr_8003E228[position];
            if (entry->id == id) {
                entry->references = (u16)(entry->references + 1);
                pp_hwEnableIrq();
                return 0;
            }
        }
    }
    if (data_registry.macro_count < 2048) {
        for (i = 0; i < MX_COUNT(macro_ranges); i++) {
            if (first < macro_ranges[i].first) {
                macro_ranges[i].first = (u16)(macro_ranges[i].first + 1);
            }
        }
        for (j = data_registry.macro_count - 1; j >= position; --j) {
            arr_8003E228[j + 1] = arr_8003E228[j];
        }
        MX_CHECK(position, arr_8003E228);
        entry = &arr_8003E228[position];
        entry->payload = (u8 *)payload;
        entry->id = id;
        entry->references = 1;
        range->count = (u16)(range->count + 1);
        data_registry.macro_count = data_registry.macro_count + 1;
        pp_hwEnableIrq();
        return 1;
    }
    pp_hwEnableIrq();
    return 0;
}

PPRet pp_thunk_dataInsertMacro(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_dataInsertMacro((u16)a[0].v.i, mxr_from(a[1].v.i));
    return r;
}
const PPPortInfo pp_info_dataInsertMacro = { "dataInsertMacro", 0x8001671Cu, "ii", 'i', 32, pp_thunk_dataInsertMacro, 'g' };
