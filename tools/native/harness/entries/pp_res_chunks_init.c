/*
 * pp_res_chunks_init -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The chunk table of the original is three words {header, count, entries} in the caller's frame or in a record; the function fills a ResChunks
 * (memory/res_chunks.h) from the resource's bytes and the header's address. The entry runs it on a local ResChunks over the block the header
 * address names and writes the three words the original stores back to the caller's table (the entries word as the original's absolute word).
 */
#include "../tools/native/harness/n64_ser.h"
#include "native/types.h"
#include "n64_nb.h"
#include "memory/res_chunks.h"

static PPRet dc_thunk_pp_res_chunks_init(const PPArg *a)
{
    PPRet r;
    ResChunks table;
    u32 header_addr = a[1].v.i;

    memset(&r, 0, sizeof r);
    memset(&table, 0, sizeof table);
    pp_res_chunks_init(a[0].v.i != 0 ? &table : NULL, n64_map_host(header_addr), header_addr);
    if (a[0].v.i != 0) {
        nb_put_u32(a[0].v.i, header_addr);
        nb_put_u32(a[0].v.i + 4, (u32)table.count);
        nb_put_u32(a[0].v.i + 8, res_chunks_word(&table, table.entries));
    }
    return r;
}
const PPPortInfo dc_info_pp_res_chunks_init = { "res_chunks_init", 0x80096C28u, "ii", 'v', 32, dc_thunk_pp_res_chunks_init, 'g' };
