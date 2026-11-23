/*
 * lookup_with_output — looks up a chunk by key and returns its offset.
 *
 * Finds the 12-byte chunk entry with the given key in a parsed chunk table (a null table is a
 * miss). On a hit it returns the entry's offset word and, if `out` is non-null, stores the
 * entry's third word (a count or a byte size depending on the chunk) there. On a miss it returns 0
 * and stores 0 to `out`. The entry words are read through the memory view of the resource block.
 *
 * ROM: 0x80096B5C (96 bytes)
 */
#include "native/types.h"
#include "native/nat_reschunks.h"

s32 pp_lookup_with_output(ResTab *table, s32 key, s32 *out);

s32 pp_lookup_with_output(ResTab *table, s32 key, s32 *out)
{
    u32 entry = 0;
    if (table != NULL) {
        s32 i;
        for (i = 0; i < table->count; i++) {
            if ((s32)nb_get_u32(table->entries + 12u * (u32)i) == key) {
                entry = table->entries + 12u * (u32)i;
                break;
            }
        }
    }
    if (entry == 0) {
        if (out != NULL)
            *out = 0;
        return 0;
    }
    if (out != NULL)
        *out = (s32)nb_get_u32(entry + 8u);
    return (s32)nb_get_u32(entry + 4u);
}
