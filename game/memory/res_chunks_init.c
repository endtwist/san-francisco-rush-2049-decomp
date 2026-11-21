/*
 * res_chunks_init — parses a loaded resource's chunk header into a table.
 *
 * Stores the header pointer, the entry count (header +4) and the entry
 * pointer (header +0) in the table (+0, +4, +8). If the header's entry word
 * does not have the top bit set it is still a file offset: the table's entry
 * pointer is made absolute (header + offset) and written back into the header,
 * and every 12-byte entry's offset word (+4) is made absolute by adding the
 * header address. A null table is ignored.
 *
 * ROM: 0x80096C28 (128 bytes)
 * Native: the table is a ResTab; the header words {entries, count} and the entries' offset words are words of the resource block, read and written
 * through the memory view at once (nb_get_u32 / nb_put_u32), so the address-based callees (res_chunk_find) see the relocation as soon as it is made.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_reschunks.h"

void pp_res_chunks_init(ResTab *table, u32 header);

/* res_chunks_init @ 0x80096C28 */
void pp_res_chunks_init(ResTab *table, u32 header)
{
    s32 i;
    if (table == NULL)
        return;
    table->header = header;
    table->entries = nb_get_u32(header);
    table->count = (s32)nb_get_u32(header + 4u);
    if (!(table->entries & 2147483648u)) {
        if (table->count > RES_ENTRIES_MAX)
            pp_fault("res chunk table too long", header);
        table->entries = table->entries + header;
        nb_put_u32(header, table->entries);
        for (i = 0; i < table->count; i++) {
            u32 offset_word = table->entries + 12u * (u32)i + 4u;

            nb_put_u32(offset_word, nb_get_u32(offset_word) + header);
        }
    }
}

PPRet pp_thunk_res_chunks_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_res_chunks_init(a[0].v.i ? (ResTab *)res_view(a[0].v.i, 3) : NULL, a[1].v.i);
    nb_views_end();
    return r;
}
const PPPortInfo pp_info_res_chunks_init = { "res_chunks_init", 0x80096C28u, "ii", 'v', 32, pp_thunk_res_chunks_init, 'g' };
