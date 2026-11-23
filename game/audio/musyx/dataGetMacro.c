/*
 * dataGetMacro — MusyX: looks up a SoundMacro by id.
 *
 * The id's top bits (id >> 6) select a {count, first} range in the 512-entry
 * range index (macro_ranges). If the range is non-empty its slice of the
 * sorted macro table (macro_table) is binary-searched.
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
    macro_search_group = group;
    if (count != 0) {
        first = macro_ranges[group].first;
        macro_search_key.key = key;
        macro_search_first = first;
        MX_CHECK(first, macro_table);
        data_lookup.macro_result = (MacroEntry *)pp_sndBSearch(&macro_search_key.key, &macro_table[first], count, sizeof macro_table[0], snd_entry_id_compare);
        if (data_lookup.macro_result != NULL) {
            return data_lookup.macro_result->payload;
        }
    }
    return NULL;
}
