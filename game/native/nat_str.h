/*
 * nat_str.h -- reading the string tables of the language resource from converted code.
 *
 * The language resource is the byte run lang_data (big-endian words, as the loader leaves it); lang_text.strs / .strings / .header and the other table
 * pointers of lang_text point into it (lang_text_parse), and a table entry is the N64 address of a string inside the run (lang_text_parse added the
 * run's base address to every entry of the tables 0, 2 and 5). The bytes keep the resource's own big-endian layout, so a converted function reads
 * a word or halfword of a table with nat_be32 / nat_be16 and gets the string an entry names with nat_str_entry (the address map turns the entry
 * back into a pointer into lang_data). At the switch the loader relocates the entries to real pointers and nat_str_entry is the entry itself; the call
 * sites keep their shape (table pointer, byte offset).
 */
#ifndef NAT_STR_H
#define NAT_STR_H
#include "native/nat.h"

static inline u32 nat_be32(const void *table, u32 off)
{
    const u8 *p = (const u8 *)table + off;

    return (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3];
}
static inline u16 nat_be16(const void *table, u32 off)
{
    const u8 *p = (const u8 *)table + off;

    return (u16)(p[0] << 8 | p[1]);
}
/* the string that the entry at byte offset `off` of the string table `table` names */
static inline const u8 *nat_str_entry(const void *table, u32 off) { return (const u8 *)nat_map_host(nat_be32(table, off)); }
#endif
