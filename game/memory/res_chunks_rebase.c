/*
 * res_chunks_rebase — re-points a parsed chunk table by an address delta.
 *
 * Takes the table, an address `base` and a delta. It stores base + delta as the table's header,
 * adds delta to the header's entry word, reloads the table's entry pointer and count from the
 * header, and adds delta to every entry's offset word. res_slot_fixup calls it when a movable
 * resource has been moved. A null table is ignored. The header words and the entries' offset words
 * are words of the resource block, read and written through the memory view at once.
 *
 * ROM: 0x80096BBC (108 bytes)
 */
#include "native/types.h"
#include "native/nat_reschunks.h"

void pp_res_chunks_rebase(ResTab *table, u32 base, u32 delta);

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
