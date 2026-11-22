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
 * Native: the table is a ResTab; the entries are searched by key directly (the entry's address is read word by word through the memory view).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_reschunks.h"
#include "native/nat.h"

s32 pp_lookup_with_output(ResTab *table, s32 key, s32 *out);

/* lookup_with_output @ 0x80096B5C */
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

PPRet pp_thunk_lookup_with_output(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_lookup_with_output(a[0].v.i ? (ResTab *)res_view(a[0].v.i, 3) : NULL, (s32)a[1].v.i, a[2].v.i ? (s32 *)res_view(a[2].v.i, 1) : NULL);
    nb_views_end();
    return r;
}
const PPPortInfo pp_info_lookup_with_output = { "lookup_with_output", 0x80096B5Cu, "iii", 'i', 32, pp_thunk_lookup_with_output, 'g' };
