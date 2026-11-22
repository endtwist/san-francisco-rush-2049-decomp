/*
 * snd_pool_find_macro — MusyX: finds a SoundMacro by id in the macro table
 * (table 0) of a resource pool, using snd_pool_find().
 *
 * ROM: 0x80014E64 (44 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"
const u8 *pp_snd_pool_find(u16 id, const u8 *entry);

const u8 *pp_snd_pool_find_macro(u16 id, const u8 *resource);

const u8 *pp_snd_pool_find_macro(u16 id, const u8 *resource)
{
    return pp_snd_pool_find(id, resource + mxr_be32(resource + 0));
}
