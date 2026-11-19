/*
 * nat_reschunks.h -- the records of a resource's chunk table, as the native functions of game/memory/res_chunks_*.c and lookup_with_output.c
 * see them.
 *
 * A loaded resource starts with a header {entries, count}; its chunk table keeps {header, count, entries}; an entry is {key, offset, size}. The words
 * `header`, `entries` and `offset` are N64 addresses (or file offsets that become addresses when the resource is placed): that is the file format,
 * the same as the relocation of lang_text_parse, so they stay u32 and the relocation is the addition the format asks for. The records they lead to
 * are made by `res_view` (the thunk side of nat_nb.h, nb_view) until the callers pass typed pointers.
 */
#ifndef NAT_RESCHUNKS_H
#define NAT_RESCHUNKS_H
#include "native/nat_nb.h"

typedef struct ResHdr { u32 entries; s32 count; } ResHdr;
typedef struct ResEnt { s32 key; u32 offset; s32 size; } ResEnt;
typedef struct ResTab { u32 header; s32 count; u32 entries; } ResTab;

#define RES_ENTRIES_MAX 0x4000          /* a table longer than this is no resource of the game (the view would be larger than the arena) */

static inline void *res_view(u32 a, u32 nwords) { return nb_view(a, nwords); }
static inline ResEnt *res_entries(u32 a, s32 count)
{
    if (count > RES_ENTRIES_MAX) pp_fault("res chunk table too long", a);
    return count > 0 ? (ResEnt *)res_view(a, 3u * (u32)count) : NULL;
}
#endif
