/*
 * dataGetLayer — MusyX: looks up a layer table by id.
 *
 * Binary-searches the sorted layer table (layer_table, layer_count entries).
 * On a hit it stores the layer's entry count through `auxiliary` (a u16
 * pointer) and returns the layer data pointer; otherwise returns 0. The
 * address of the last entry found (or 0) is left in layer_found_entry.
 *
 * ROM: 0x80016F80 (152 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_thunk.h"
#include "musyx_native.h"
#include "musyx_search.h"

const u8 *pp_dataGetLayer(u16 key, u16 *auxiliary);

const u8 *pp_dataGetLayer(u16 key, u16 *auxiliary)
{
    LayerEntry *entry;
    const u8 *value;
    layer_search_key = key;
    entry = (LayerEntry *)pp_sndBSearch(&layer_search_key, &layer_table[0], data_registry.layer_count, sizeof layer_table[0], snd_entry_id_compare);
    if (entry != NULL) {
        *auxiliary = entry->parameter;
        value = entry->payload;
        layer_found_entry = MX_ADDR(entry);
        return value;
    }
    layer_found_entry = 0;
    return NULL;
}
