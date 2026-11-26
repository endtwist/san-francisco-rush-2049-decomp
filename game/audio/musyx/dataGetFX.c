/*
 * dataGetFX — MusyX: looks up a sound effect id in all registered SFX
 * groups.
 *
 * Walks the registered SFX groups (fx_count entries of fx_group_table, each
 * {id, count, descriptors}) and binary-searches each group's FX
 * descriptors for the id. Returns the first matching descriptor, or NULL.
 *
 * ROM: 0x80017040 (200 bytes)
 */
#include "native/types.h"
#include "musyx_native.h"
#include "musyx_search.h"
#include "musyx.h"

/* The descriptor (FX_DESC_SIZE resource bytes, musyx_native.h) of effect `key`, or NULL. */
u8 *pp_dataGetFX(u16 key)
{
    s32 i;
    u8 *entry;
    MX_CHECK_COUNT(data_fx_registry.fx_count, fx_group_table);
    fx_search_key.key = key;
    for (i = 0; i < data_fx_registry.fx_count; i++) {
        entry = (u8 *)pp_sndBSearch(&fx_search_key.key, fx_group_table[i].descriptors, (s32)fx_group_table[i].count, FX_DESC_SIZE, snd_fx_compare);
        if (entry != NULL) {
            return entry;
        }
    }
    return NULL;
}
