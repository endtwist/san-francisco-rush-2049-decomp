/*
 * snd_group_remove_keymaps — MusyX: drops a reference on each keymap id in
 * the 0xFFFF-terminated list `ids` with dataRemoveKeymap().
 *
 * ROM: 0x80015178 (88 bytes)
 */
#include "native/types.h"
#include "musyx_native.h"
#include "musyx.h"


void snd_group_remove_keymaps(const u8 *ids)
{
    u16 id;
    id = mxr_be16(ids);
    while (id != 0xFFFF) {
        dataRemoveKeymap(id);
        ids += 2;
        id = mxr_be16(ids);
    }
}
