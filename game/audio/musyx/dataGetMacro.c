/*
 * dataGetMacro — MusyX: looks up a SoundMacro by id.
 *
 * The id's top bits (id >> 6) select a {count, first} range in the 512-entry
 * range index (macro_ranges). If the range is non-empty its slice of the
 * sorted macro table (arr_8003E228) is binary-searched.
 * Returns the macro data pointer, or 0 if the id is not registered.
 *
 * ROM: 0x80016C20 (192 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"
#include "musyx_search.h"

u8 *pp_dataGetMacro(u16 key);

u8 *pp_dataGetMacro(u16 key)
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
        data_lookup.macro_result = (arr_8003E228_t *)pp_sndBSearch(&unk_80042638.key, &arr_8003E228[first], count, sizeof arr_8003E228[0], snd_entry_id_compare);
        if (data_lookup.macro_result != NULL) {
            return data_lookup.macro_result->payload;
        }
    }
    return NULL;
}

PPRet pp_thunk_dataGetMacro(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    { const u8 *program = pp_dataGetMacro((u16)a[0].v.i); r.i = program != NULL ? MX_ADDR(program) : 0; }
    return r;
}
const PPPortInfo pp_info_dataGetMacro = { "dataGetMacro", 0x80016C20u, "i", 'i', 32, pp_thunk_dataGetMacro, 'g' };
