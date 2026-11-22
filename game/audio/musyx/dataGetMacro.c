/*
 * dataGetMacro — MusyX: looks up a SoundMacro by id.
 *
 * The id's top bits (id >> 6) select a {count, first} range in the 512-entry
 * range index at 0x8003DA28. If the range is non-empty its slice of the
 * sorted macro table (8-byte entries at 0x8003E228) is binary-searched.
 * Returns the macro data pointer, or 0 if the id is not registered.
 *
 * ROM: 0x80016C20 (192 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"
#include "rom_calls.h"
u32 pp_sndBSearch(u32 key, u32 base, s32 count, s32 size, u32 compare);

u32 pp_dataGetMacro(u16 key);

u32 pp_dataGetMacro(u16 key)
{
    s32 group;
    s32 first;
    s32 count;
    group = key >> 6;
    MX_CHECK(group, macro_ranges);
    count = macro_ranges[group].count;
    unk_80042634 = group;
    if (count != 0) {
        first = macro_ranges[group].first;
        unk_80042638.key = key;
        unk_80042630 = first;
        MX_CHECK(first, arr_8003E228);
        /* the key record starts 4 bytes before its only member */
        data_lookup.macro_result = MX_PTR(arr_8003E228_t, pp_sndBSearch(MX_ADDR(&unk_80042638) - 4u, MX_ADDR(&arr_8003E228[first]), count, 8, 0x80016BF8u));
        if (data_lookup.macro_result != 0) {
            return data_lookup.macro_result->payload;
        }
    }
    return 0;
}

PPRet pp_thunk_dataGetMacro(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_dataGetMacro((u16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_dataGetMacro = { "dataGetMacro", 0x80016C20u, "i", 'i', 32, pp_thunk_dataGetMacro, 'g' };
