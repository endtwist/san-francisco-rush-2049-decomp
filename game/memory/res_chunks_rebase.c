/*
 * res_chunks_rebase — re-points a parsed chunk table by an address delta.
 *
 * Takes the table, an address a and a delta d. It stores a + d as the table's
 * header pointer, adds d to the header's entry word, reloads the table's entry
 * pointer and count from the header, and adds d to every entry's offset word
 * (+4). res_slot_fixup calls it when a movable resource has been moved. A null
 * table is ignored.
 *
 * ROM: 0x80096BBC (108 bytes)
 * Native: the table is a ResTab, the header a ResHdr, an entry a ResEnt (nat_reschunks.h); the words that hold addresses are the resource
 * file's own.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_reschunks.h"

void pp_res_chunks_rebase(ResTab *table, u32 base, u32 delta);

/* res_chunks_rebase @ 0x80096BBC */
void pp_res_chunks_rebase(ResTab *table, u32 base, u32 delta)
{
    ResHdr *header;
    ResEnt *entries;
    s32 i;
    if (table == NULL)
        return;
    table->header = base + delta;
    header = (ResHdr *)res_view(table->header, 2);
    header->entries = header->entries + delta;
    table->entries = header->entries;
    table->count = header->count;
    entries = res_entries(table->entries, table->count);
    for (i = 0; i < table->count; i++)
        entries[i].offset = entries[i].offset + delta;
}

PPRet pp_thunk_res_chunks_rebase(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_res_chunks_rebase(a[0].v.i ? (ResTab *)res_view(a[0].v.i, 3) : NULL, a[1].v.i, a[2].v.i);
    nb_views_end();
    return r;
}
const PPPortInfo pp_info_res_chunks_rebase = { "res_chunks_rebase", 0x80096BBCu, "iii", 'v', 32, pp_thunk_res_chunks_rebase, 'g' };
