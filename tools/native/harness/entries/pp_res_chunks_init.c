/*
 * pp_res_chunks_init -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The chunk table (ResTab: header, count, entries; N64 words of the file format) lives in the caller's frame or in a record: the entry reads its three
 * words into a local ResTab and writes back the words the function changed. The resource block the header is read from is an address (its words are
 * read and relocated through the accessors by the function).
 */
#include "native/types.h"
#include "native/nat_reschunks.h"

void pp_res_chunks_init(ResTab *table, void *header_block);

static PPRet dc_thunk_pp_res_chunks_init(const PPArg *a)
{
    PPRet r;
    ResTab table, before;

    memset(&r, 0, sizeof r);
    memset(&table, 0, sizeof table);
    if (a[0].v.i != 0) {
        table.header = nb_get_u32(a[0].v.i);
        table.count = (s32)nb_get_u32(a[0].v.i + 4);
        table.entries = nb_get_u32(a[0].v.i + 8);
    }
    before = table;
    pp_res_chunks_init(a[0].v.i != 0 ? &table : NULL, nat_map_host(a[1].v.i));
    if (a[0].v.i != 0) {
        if (table.header != before.header)
            nb_put_u32(a[0].v.i, table.header);
        if (table.count != before.count)
            nb_put_u32(a[0].v.i + 4, (u32)table.count);
        if (table.entries != before.entries)
            nb_put_u32(a[0].v.i + 8, table.entries);
    }
    return r;
}
const PPPortInfo dc_info_pp_res_chunks_init = { "res_chunks_init", 0x80096C28u, "ii", 'v', 32, dc_thunk_pp_res_chunks_init, 'g' };
