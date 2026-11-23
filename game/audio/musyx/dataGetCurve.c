/*
 * dataGetCurve — MusyX: looks up a curve by id.
 *
 * Binary-searches the sorted curve table (curve_table, curve_count entries)
 * with sndBSearch() and returns the entry's data pointer, or 0 if the id is
 * not registered. The search key is kept in a static scratch slot.
 *
 * ROM: 0x80016E68 (120 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"
#include "musyx_search.h"

const u8 *pp_dataGetCurve(u16 key);

const u8 *pp_dataGetCurve(u16 key)
{
    curve_search_key.key = key;
    data_lookup.curve_result = (CurveEntry *)pp_sndBSearch(&curve_search_key.key, curve_table, data_sample_registry.curve_count, sizeof curve_table[0], snd_entry_id_compare);
    if (data_lookup.curve_result != NULL) {
        return data_lookup.curve_result->payload;
    }
    return NULL;
}
