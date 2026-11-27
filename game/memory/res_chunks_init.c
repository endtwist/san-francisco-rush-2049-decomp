/*
 * res_chunks_init — parses a loaded resource's chunk header into a table.
 *
 * Stores the header, the entry count and the entry pointer of the resource block in the table
 * (ResChunks). If the header's entry word does not have the top bit set it is still a file offset:
 * the table's entry pointer is made absolute (header + offset) and written back into the header,
 * and every 12-byte entry's offset word is made absolute by adding the header address. A null
 * table is ignored. The header words {entries, count} and the entries' offset words are big-endian
 * words of the resource's bytes (memory/res_chunks.h); the table keeps the bytes and the address the
 * original gives them, so the absolute words are the original's.
 *
 * ROM: 0x80096C28 (128 bytes)
 */
#include "native/types.h"
#include "memory/res_chunks.h"

/* header_block: the resource's bytes; header_addr: the address the original gives them */
void pp_res_chunks_init(ResChunks *table, void *header_block, u32 header_addr)
{
    s32 i;
    u32 entries;

    if (table == NULL)
        return;
    table->header = (u8 *)header_block;
    table->header_addr = header_addr;
    entries = res_be32(table->header);
    table->count = (s32)res_be32(table->header + 4);
    if (!(entries & 2147483648u)) {
        if (table->count > RES_ENTRIES_MAX)
            pp_fault("res chunk table too long", header_addr);
        entries = entries + header_addr;
        res_be32_put(table->header, entries);
        table->entries = res_chunks_at(table, entries);
        for (i = 0; i < table->count; i++) {
            u8 *offset_word = table->entries + RES_ENTRY_SIZE * (u32)i + 4;

            res_be32_put(offset_word, res_be32(offset_word) + header_addr);
        }
    } else {
        table->entries = res_chunks_at(table, entries);
    }
}
