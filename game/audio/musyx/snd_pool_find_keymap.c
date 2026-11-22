/*
 * snd_pool_find_keymap — MusyX: finds a keymap by id in the keymap table
 * (table 2) of a resource pool, using snd_pool_find().
 *
 * ROM: 0x80014EBC (44 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#include "musyx_native.h"
const u8 *pp_snd_pool_find(u16 id, const u8 *entry);

const u8 *pp_snd_pool_find_keymap(u16 id, const u8 *resource);

const u8 *pp_snd_pool_find_keymap(u16 id, const u8 *resource)
{
    return pp_snd_pool_find(id, resource + mxr_be32(resource + 8));
}

PPRet pp_thunk_snd_pool_find_keymap(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = nat_map_n64(pp_snd_pool_find_keymap((u16)a[0].v.i, mxr_ptr(a[1].v.i)));
    return r;
}
const PPPortInfo pp_info_snd_pool_find_keymap = { "snd_pool_find_keymap", 0x80014EBCu, "ii", 'i', 32, pp_thunk_snd_pool_find_keymap, 'g' };
