/*
 * dataGetKeymap — MusyX: looks up a keymap by id.
 *
 * Binary-searches the sorted keymap table (keymap_table, keymap_count
 * entries) and returns the keymap data pointer, or 0 if the id is not
 * registered.
 *
 * ROM: 0x80016EE0 (120 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"
#include "musyx_search.h"

const u8 *pp_dataGetKeymap(u16 key);

const u8 *pp_dataGetKeymap(u16 key)
{
    keymap_search_key = key;
    data_lookup.keymap_result = (KeymapEntry *)pp_sndBSearch(&keymap_search_key, &keymap_table[0], data_registry.keymap_count, sizeof keymap_table[0], snd_entry_id_compare);
    if (data_lookup.keymap_result != NULL)
        return data_lookup.keymap_result->payload;
    return NULL;
}
