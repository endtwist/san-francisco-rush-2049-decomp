/*
 * pp_res_chunks_init -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The recorded chunk table is the original's three words {header, count, entries} in the caller's frame or a record; the second argument is the
 * resource block's address. The entry gives the function the block's bytes in place and that address (memory/res_chunks.h: the base of the absolute
 * words), then writes back the three table words the function changed: the header address, the count and the entries' address.
 */
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_nb.h"
#include "memory/res_chunks.h"

static PPRet dc_thunk_pp_res_chunks_init(const PPArg *a)
{
    PPRet r;
    ResChunks table;
    u32 before[3] = { 0, 0, 0 }, after[3];

    memset(&r, 0, sizeof r);
    memset(&table, 0, sizeof table);
    if (a[0].v.i != 0) {
        before[0] = nb_get_u32(a[0].v.i);
        before[1] = nb_get_u32(a[0].v.i + 4);
        before[2] = nb_get_u32(a[0].v.i + 8);
        table.header_addr = before[0];
        table.header = (u8 *)nat_map_host(before[0]);
        table.count = (s32)before[1];
        table.entries = (u8 *)nat_map_host(before[2]);
    }
    pp_res_chunks_init(a[0].v.i != 0 ? &table : NULL, nat_map_host(a[1].v.i), a[1].v.i);
    if (a[0].v.i != 0) {
        after[0] = table.header_addr;
        after[1] = (u32)table.count;
        after[2] = res_chunks_word(&table, table.entries);
        for (int k = 0; k < 3; k++)
            if (after[k] != before[k])
                nb_put_u32(a[0].v.i + 4u * (u32)k, after[k]);
    }
    return r;
}
const PPPortInfo dc_info_pp_res_chunks_init = { "res_chunks_init", 0x80096C28u, "ii", 'v', 32, dc_thunk_pp_res_chunks_init, 'g' };
