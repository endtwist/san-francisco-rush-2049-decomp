/*
 * lookup_with_output — looks up a chunk by key and returns its offset.
 *
 * Finds the 12-byte chunk entry with the given key in a parsed chunk table (a null table is a
 * miss). On a hit it returns the chunk the entry's offset word names (its bytes in the resource) and,
 * if `out` is non-null, stores the entry's third word (a count or a byte size depending on the chunk)
 * there. On a miss it returns NULL and stores 0 to `out`. The entry words are big-endian words of the
 * resource's bytes (memory/res_chunks.h).
 *
 * ROM: 0x80096B5C (96 bytes)
 */
#include "native/types.h"
#include "memory/res_chunks.h"

void *pp_lookup_with_output(ResChunks *table, s32 key, s32 *out)
{
    const u8 *entry = NULL;

    if (table != NULL) {
        s32 i;
        for (i = 0; i < table->count; i++) {
            if ((s32)res_be32(table->entries + RES_ENTRY_SIZE * (u32)i) == key) {
                entry = table->entries + RES_ENTRY_SIZE * (u32)i;
                break;
            }
        }
    }
    if (entry == NULL) {
        if (out != NULL)
            *out = 0;
        return NULL;
    }
    if (out != NULL)
        *out = (s32)res_be32(entry + 8);
    return res_chunks_at(table, res_be32(entry + 4));
}
