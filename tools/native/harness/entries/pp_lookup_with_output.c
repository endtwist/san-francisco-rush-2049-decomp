/*
 * pp_lookup_with_output -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The chunk table of the original is three words {header, count, entries} in the caller's frame or in a record, the out value a word of the caller.
 * The entry makes a local ResChunks (memory/res_chunks.h) over the bytes of the resource the header word names, gives the function a local for the
 * out value, writes the value back when the function changed it and answers the original's absolute word of the chunk the function returns.
 */
#include "../tools/native/harness/nat_ser.h"
#include "native/types.h"
#include "nat_nb.h"
#include "memory/res_chunks.h"

static PPRet dc_thunk_pp_lookup_with_output(const PPArg *a)
{
    PPRet r;
    ResChunks table;
    s32 out = 0, out0 = 0;
    void *chunk;

    memset(&r, 0, sizeof r);
    memset(&table, 0, sizeof table);
    if (a[0].v.i != 0) {
        u32 entries = nb_get_u32(a[0].v.i + 8);

        /* the function reads the count and the entries words only (a recorded call holds no header word): the entries word is the base of the absolute
         * words then, the resource's bytes before and after it are those of the same block */
        table.header_addr = nb_get_u32(a[0].v.i) != 0 ? nb_get_u32(a[0].v.i) : entries;
        table.header = (u8 *)nat_map_host(table.header_addr);
        table.count = (s32)nb_get_u32(a[0].v.i + 4);
        table.entries = res_chunks_at(&table, entries);
    }
    if (a[2].v.i != 0)
        out = out0 = (s32)nb_get_u32(a[2].v.i);
    chunk = pp_lookup_with_output(a[0].v.i != 0 ? &table : NULL, (s32)a[1].v.i, a[2].v.i != 0 ? &out : NULL);
    r.i = res_chunks_word(&table, chunk);
    if (a[2].v.i != 0 && out != out0)
        nb_put_u32(a[2].v.i, (u32)out);
    return r;
}
const PPPortInfo dc_info_pp_lookup_with_output = { "lookup_with_output", 0x80096B5Cu, "iii", 'i', 32, dc_thunk_pp_lookup_with_output, 'g' };
