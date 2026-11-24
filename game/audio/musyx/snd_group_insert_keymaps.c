/*
 * snd_group_insert_keymaps — MusyX: registers a group's keymaps.
 *
 * For each id in the 0xFFFF-terminated list `ids`, finds the keymap in the
 * resource pool `resources` and calls dataInsertKeymap() with its data.
 *
 * ROM: 0x80014FEC (108 bytes)
 */
#include "native/types.h"
#include "musyx_native.h"
#include "musyx.h"


void pp_snd_group_insert_keymaps(const u8 *ids, const u8 *resources)
{
    u16 id;
    const u8 *entry;
    while ((id = mxr_be16(ids)) != 0xFFFF) {
        entry = pp_snd_pool_find_keymap(id, resources);
        if (entry != NULL) {
            pp_dataInsertKeymap(id, entry + 8);
        }
        ids += 2;
    }
}
