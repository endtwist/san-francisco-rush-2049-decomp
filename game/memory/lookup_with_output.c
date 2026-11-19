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
 * Native: the table is a ResTab and an entry a ResEnt (nat_reschunks.h); res_chunk_find stays a registry call and its answer becomes the
 * entry record.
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
    ResEnt *entry = NULL;
    if (table != NULL)
        entry = (ResEnt *)res_view(res_chunk_find(nat_map_n64(table), key), 3);
    if (entry == NULL) {
        if (out != NULL)
            *out = 0;
        return 0;
    }
    if (out != NULL)
        *out = entry->size;
    return (s32)entry->offset;
}

PPRet pp_thunk_lookup_with_output(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_lookup_with_output(a[0].v.i ? (ResTab *)res_view(a[0].v.i, 3) : NULL, (s32)a[1].v.i, a[2].v.i ? (s32 *)res_view(a[2].v.i, 1) : NULL);
    nb_views_end();
    return r;
}
const PPPortInfo pp_info_lookup_with_output = { "lookup_with_output", 0x80096B5Cu, "iii", 'i', 32, pp_thunk_lookup_with_output, 'g' };
