/*
 * snd_pool_find_keymap — MusyX: finds a keymap by id in the keymap table
 * (table 2) of a resource pool, using snd_pool_find().
 *
 * ROM: 0x80014EBC (44 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"
const u8 *pp_snd_pool_find(u16 id, const u8 *entry);

const u8 *pp_snd_pool_find_keymap(u16 id, const u8 *resource);

const u8 *pp_snd_pool_find_keymap(u16 id, const u8 *resource)
{
    return pp_snd_pool_find(id, resource + mxr_be32(resource + 8));
}
