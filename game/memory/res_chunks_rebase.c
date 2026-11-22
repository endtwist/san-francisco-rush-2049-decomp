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
 * Native: the table is a ResTab; the header words {entries, count} and the entries' offset words are words of the resource block, read and written
 * through the memory view at once (nb_get_u32 / nb_put_u32).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_reschunks.h"
#include "native/nat.h"

void pp_res_chunks_rebase(ResTab *table, u32 base, u32 delta);

/* res_chunks_rebase @ 0x80096BBC */
void pp_res_chunks_rebase(ResTab *table, u32 base, u32 delta)
{
    s32 i;
    if (table == NULL)
        return;
    table->header = base + delta;
    table->entries = nb_get_u32(table->header) + delta;
    nb_put_u32(table->header, table->entries);
    table->count = (s32)nb_get_u32(table->header + 4u);
    if (table->count > RES_ENTRIES_MAX)
        pp_fault("res chunk table too long", table->entries);
    for (i = 0; i < table->count; i++) {
        u32 offset_word = table->entries + 12u * (u32)i + 4u;

        nb_put_u32(offset_word, nb_get_u32(offset_word) + delta);
    }
}

PPRet pp_thunk_res_chunks_rebase(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_res_chunks_rebase(a[0].v.i ? (ResTab *)res_view(a[0].v.i, 3) : NULL, a[1].v.i, a[2].v.i);
    nb_views_end();
    return r;
}
const PPPortInfo pp_info_res_chunks_rebase = { "res_chunks_rebase", 0x80096BBCu, "iii", 'v', 32, pp_thunk_res_chunks_rebase, 'g' };
