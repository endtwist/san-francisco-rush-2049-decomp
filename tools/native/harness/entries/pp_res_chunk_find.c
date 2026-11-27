/*
 * pp_res_chunk_find -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The function takes a table of {count, pointer to the 12-byte entries}. The entry reads the count and the entry words of the chunk table (the
 * three words header, count, entries) into a local table, registers the entry words in the address map so the entry pointer the function returns maps back to its
 * N64 address, and frees the copy.
 */
#include "../tools/native/harness/nat_ser.h"
#include "native/types.h"
#include "nat_nb.h"
#include "memory/res_chunks.h"

typedef struct DcResChunk { s32 key; s32 offset; s32 count_or_size; } DcResChunk;
typedef struct DcResChunkTable { s32 count; DcResChunk *tbl; } DcResChunkTable;

DcResChunk *pp_res_chunk_find(const DcResChunkTable *h, s32 key);

static PPRet dc_thunk_pp_res_chunk_find(const PPArg *a)
{
    PPRet r;
    DcResChunkTable table;
    DcResChunk *entries = NULL, *found;
    const DcResChunkTable *h = NULL;

    memset(&r, 0, sizeof r);
    if (a[0].v.i != 0) {
        u32 base = nb_get_u32(a[0].v.i + 8);
        s32 count = (s32)nb_get_u32(a[0].v.i + 4);

        if (count > RES_ENTRIES_MAX)
            pp_fault("res_chunk_find: table too long", a[0].v.i);
        entries = (DcResChunk *)nb_load_words(base, count > 0 ? 3u * (u32)count : 0, NULL);
        table.count = count;
        table.tbl = entries;
        h = &table;
    }
    found = pp_res_chunk_find(h, (s32)a[1].v.i);
    r.i = found != NULL ? nat_map_n64(found) : 0;
    if (entries != NULL)
        nb_free(entries);
    return r;
}
const PPPortInfo dc_info_pp_res_chunk_find = { "res_chunk_find", 0x80096B00u, "ii", 'i', 32, dc_thunk_pp_res_chunk_find, 'g' };
