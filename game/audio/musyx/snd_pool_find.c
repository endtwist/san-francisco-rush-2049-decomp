/*
 * snd_pool_find — MusyX: finds an entry by id in a resource pool table.
 *
 * The entries form a chain: each starts with the offset of the next
 * (0xFFFFFFFF ends the chain) and has its u16 id at offset 4. Returns the
 * entry address, or 0.
 *
 * ROM: 0x80014E1C (72 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"

const u8 *pp_snd_pool_find(u16 id, const u8 *entry);

const u8 *pp_snd_pool_find(u16 id, const u8 *entry)
{
    u32 offset;
    while ((offset = mxr_be32(entry)) != 4294967295u) {
        if (mxr_be16(entry + 4) == id) {
            return entry;
        }
        entry = entry + offset;
    }
    return NULL;
}
