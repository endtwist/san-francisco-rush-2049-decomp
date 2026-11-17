/*
 * snd_group_insert_keymaps — MusyX: registers a group's keymaps.
 *
 * For each id in the 0xFFFF-terminated list `ids`, finds the keymap in the
 * resource pool `resources` and calls dataInsertKeymap() with its data.
 *
 * ROM: 0x80014FEC (108 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"

void pp_snd_group_insert_keymaps(u32 ids, u32 resources);

void pp_snd_group_insert_keymaps(u32 ids, u32 resources)
{
    {
        u16 id;
        u32 entry;
        while ((id = pp_ld_u16(ids)) != 65535)
            {
                entry = snd_pool_find_keymap(id, resources);
                if (entry != 0)
                    {
                        dataInsertKeymap(pp_ld_u16(ids), entry + 8 * 1u);
                    }
                ({ u32 _o = ids; ids += 2u; ids; });
            }
    }
}

PPRet pp_thunk_snd_group_insert_keymaps(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_group_insert_keymaps(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_snd_group_insert_keymaps = { "snd_group_insert_keymaps", 0x80014FECu, "ii", 'v', 32, pp_thunk_snd_group_insert_keymaps, 'g' };
