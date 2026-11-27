/*
 * res_chunks_rebase — re-points a parsed chunk table by an address delta.
 *
 * Takes the table, the block at `base` and a delta. It stores base + delta as the table's header,
 * adds delta to the header's entry word, reloads the table's entry pointer and count from the
 * header, and adds delta to every entry's offset word. res_slot_fixup calls it when a movable
 * resource has been moved. A null table is ignored. The header words and the entries' offset words
 * are big-endian words of the resource's bytes (memory/res_chunks.h).
 *
 * ROM: 0x80096BBC (108 bytes)
 */
#include "native/types.h"
#include "memory/res_chunks.h"

/* block, block_addr: the resource's bytes and the address the original gives them (its `base`) */
void pp_res_chunks_rebase(ResChunks *table, void *block, u32 block_addr, u32 delta)
{
    s32 i;
    u32 entries;

    if (table == NULL)
        return;
    table->header = (u8 *)block + delta;
    table->header_addr = block_addr + delta;
    entries = res_be32(table->header) + delta;
    res_be32_put(table->header, entries);
    table->entries = res_chunks_at(table, entries);
    table->count = (s32)res_be32(table->header + 4);
    if (table->count > RES_ENTRIES_MAX)
        pp_fault("res chunk table too long", entries);
    for (i = 0; i < table->count; i++) {
        u8 *offset_word = table->entries + RES_ENTRY_SIZE * (u32)i + 4;

        res_be32_put(offset_word, res_be32(offset_word) + delta);
    }
}
