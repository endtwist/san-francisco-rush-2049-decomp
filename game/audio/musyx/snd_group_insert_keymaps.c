/*
 * snd_group_insert_keymaps — MusyX: registers a group's keymaps.
 *
 * For each id in the 0xFFFF-terminated list `ids`, finds the keymap in the
 * resource pool `resources` and calls dataInsertKeymap() with its data.
 *
 * ROM: 0x80014FEC (108 bytes)
 */
#include "pp_rt.h"

void pp_snd_group_insert_keymaps(u32 ids, u32 resources);

void pp_snd_group_insert_keymaps(u32 ids, u32 resources)
{
    {
        u16 id;
        u32 entry;
        while ((id = pp_ld_u16(ids)) != 65535)
            {
                entry = pp_call_i(0x80014EBCu, "ii", "snd_pool_find_keymap", 2, pp_ai(id), pp_ai(resources));
                if (entry != 0)
                    {
                        (s32)pp_call_i(0x80015720u, "ii", "dataInsertKeymap", 2, pp_ai(pp_ld_u16(ids)), pp_ai(entry + 8 * 1u));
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
