/*
 * pp_lookup_with_output -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The recorded chunk table is the original's three words {header, count, entries} in the caller's frame or a record; the out value is a word of the
 * caller. The entry makes the ResChunks of memory/res_chunks.h from them (the header's and the entries' bytes in place, the header's address as the
 * base of the absolute words), gives the function a local for the out value and writes the value back when the function changed it. The return value
 * is the original's address of the chunk the function found.
 */
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_nb.h"
#include "memory/res_chunks.h"

static PPRet dc_thunk_pp_lookup_with_output(const PPArg *a)
{
    PPRet r;
    ResChunks table;
    s32 out = 0, out0 = 0;
    void *found;

    memset(&r, 0, sizeof r);
    memset(&table, 0, sizeof table);
    if (a[0].v.i != 0) {
        table.header_addr = nb_get_u32(a[0].v.i);
        table.header = (u8 *)nat_map_host(table.header_addr);
        table.count = (s32)nb_get_u32(a[0].v.i + 4);
        table.entries = (u8 *)nat_map_host(nb_get_u32(a[0].v.i + 8));
    }
    if (a[2].v.i != 0)
        out = out0 = (s32)nb_get_u32(a[2].v.i);
    found = pp_lookup_with_output(a[0].v.i != 0 ? &table : NULL, (s32)a[1].v.i, a[2].v.i != 0 ? &out : NULL);
    r.i = found != NULL ? res_chunks_word(&table, found) : 0u;
    if (a[2].v.i != 0 && out != out0)
        nb_put_u32(a[2].v.i, (u32)out);
    return r;
}
const PPPortInfo dc_info_pp_lookup_with_output = { "lookup_with_output", 0x80096B5Cu, "iii", 'i', 32, dc_thunk_pp_lookup_with_output, 'g' };
