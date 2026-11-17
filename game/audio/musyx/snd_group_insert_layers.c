/*
 * snd_group_insert_layers — MusyX: registers a group's layer tables.
 *
 * For each id in the 0xFFFF-terminated list `ids`, finds the layer in the
 * resource pool `resources` and calls dataInsertLayer() with its data and
 * entry count.
 *
 * ROM: 0x80015058 (112 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"

void pp_snd_group_insert_layers(u32 ids, u32 resources);

void pp_snd_group_insert_layers(u32 ids, u32 resources)
{
    {
        u16 id;
        u32 entry;
        while ((id = pp_ld_u16(ids)) != 65535)
            {
                entry = snd_pool_find_layer(id, resources);
                if (entry != 0)
                    {
                        dataInsertLayer(pp_ld_u16(ids), entry + 12 * 1u, pp_ld_u16(entry + 10 /*ResourceEntry.parameter*/));
                    }
                ({ u32 _o = ids; ids += 2u; ids; });
            }
    }
}

PPRet pp_thunk_snd_group_insert_layers(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_group_insert_layers(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_snd_group_insert_layers = { "snd_group_insert_layers", 0x80015058u, "ii", 'v', 32, pp_thunk_snd_group_insert_layers, 'g' };
