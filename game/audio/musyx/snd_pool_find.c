/*
 * snd_pool_find — MusyX: finds an entry by id in a resource pool table.
 *
 * The entries form a chain: each starts with the offset of the next
 * (0xFFFFFFFF ends the chain) and has its u16 id at offset 4. Returns the
 * entry address, or 0.
 *
 * ROM: 0x80014E1C (72 bytes)
 */
#include "pp_rt.h"
#include "records.h"

u32 pp_snd_pool_find(u16 id, u32 entry);

u32 pp_snd_pool_find(u16 id, u32 entry)
{
    {
        u32 offset;
        while ((offset = pp_ld_u32(entry + 0 /*RelativeEntry.next_offset*/)) != 4294967295u)
            {
                if (LDR(heap_80097798_12544, entry, id) == id)
                    {
                        return entry;
                    }
                entry = entry + offset * 1u;
            }
        return 0;
    }
}

PPRet pp_thunk_snd_pool_find(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_snd_pool_find((u16)a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_snd_pool_find = { "snd_pool_find", 0x80014E1Cu, "ii", 'i', 32, pp_thunk_snd_pool_find, 'g' };
