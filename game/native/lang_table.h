/*
 * lang_table.h -- reading the string tables of the language resource.
 *
 * The language resource is one block (the payload of resource slot lang_res_slot, big-endian words as the loader leaves it); lang_text.strs / .strings /
 * .header / .ptrs5 point into it (lang_text_parse). An entry of the tables 0, 2 and 5 names a string of the block: lang_text_parse relocates it as the
 * original does, adding the slot's data word (the block's origin, heap_payload_origin: a value), so the block's bytes are the original's. The entry less
 * the block's origin is the string's offset in the block, and lang_table_string reads the block at that offset: no entry is ever taken as an address.
 * The block begins with table 0's count word, so it is the four bytes before lang_text.strs.
 */
#ifndef LANG_TABLE_H
#define LANG_TABLE_H
#include "native/types.h"

u32 heap_payload_origin(const void *p);     /* native/heap.h: the original's address of a byte of a heap payload */

/* the big-endian word / halfword at byte offset `off` of a table */
static inline u32 bytes_be32(const void *table, u32 off)
{
    const u8 *p = (const u8 *)table + off;

    return (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3];
}
static inline u16 bytes_be16(const void *table, u32 off)
{
    const u8 *p = (const u8 *)table + off;

    return (u16)(p[0] << 8 | p[1]);
}

/* the language block lang_text_parse set the tables up from */
static inline const u8 *lang_table_block(void)
{
    return (const u8 *)lang_text.strs - 4;
}

/* the string that the entry at byte offset `off` of the string table `table` names: the block at the entry's offset */
static inline const u8 *lang_table_string(const void *table, u32 off)
{
    const u8 *block = lang_table_block();

    return block + (bytes_be32(table, off) - heap_payload_origin(block));
}
#endif
