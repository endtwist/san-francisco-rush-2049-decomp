/*
 * snd_pool_find_keymap — MusyX: finds a keymap by id in the keymap table
 * (table 2) of a resource pool, using snd_pool_find().
 *
 * ROM: 0x80014EBC (44 bytes)
 */
#include "pp_rt.h"

u32 pp_snd_pool_find_keymap(u16 id, u32 resource);

u32 pp_snd_pool_find_keymap(u16 id, u32 resource)
{
    {
        return pp_call_i(0x80014E1Cu, "ii", "snd_pool_find", 2, pp_ai(id), pp_ai(resource + pp_ld_u32(resource + 0 /*ResourceOffsets.offsets*/ + 2 * 4u) * 1u));
    }
}

PPRet pp_thunk_snd_pool_find_keymap(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_snd_pool_find_keymap((u16)a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_snd_pool_find_keymap = { "snd_pool_find_keymap", 0x80014EBCu, "ii", 'i', 32, pp_thunk_snd_pool_find_keymap, 'g' };
