/*
 * lookup_with_output — looks up a chunk by key and returns its offset.
 *
 * Finds the 12-byte chunk entry with the given key in a parsed chunk table
 * (res_chunk_find; a null table is a miss). On a hit it returns the entry's
 * offset word (+4) and, if out is non-null, stores the entry's third word
 * (+8, a count or a byte size depending on the chunk) there. On a miss it
 * returns 0 and stores 0 to out.
 *
 * ROM: 0x80096B5C (96 bytes)
 * Native: the table is a ResTab; res_chunk_find stays a registry call and its answer, the entry's address, is read word by word through the memory view.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_reschunks.h"
#include "rom_calls.h"

s32 pp_lookup_with_output(ResTab *table, s32 key, s32 *out);

/* lookup_with_output @ 0x80096B5C */
s32 pp_lookup_with_output(ResTab *table, s32 key, s32 *out)
{
    u32 entry = 0;
    if (table != NULL)
        entry = res_chunk_find(nat_map_n64(table), key);
    if (entry == 0) {
        if (out != NULL)
            *out = 0;
        return 0;
    }
    if (out != NULL)
        *out = (s32)nb_get_u32(entry + 8u);
    return (s32)nb_get_u32(entry + 4u);
}
