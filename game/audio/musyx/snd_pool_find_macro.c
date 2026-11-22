/*
 * snd_pool_find_macro — MusyX: finds a SoundMacro by id in the macro table
 * (table 0) of a resource pool, using snd_pool_find().
 *
 * ROM: 0x80014E64 (44 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#include "musyx_native.h"
const u8 *pp_snd_pool_find(u16 id, const u8 *entry);

const u8 *pp_snd_pool_find_macro(u16 id, const u8 *resource);

const u8 *pp_snd_pool_find_macro(u16 id, const u8 *resource)
{
    return pp_snd_pool_find(id, resource + mxr_be32(resource + 0));
}

PPRet pp_thunk_snd_pool_find_macro(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = nat_map_n64(pp_snd_pool_find_macro((u16)a[0].v.i, mxr_ptr(a[1].v.i)));
    return r;
}
const PPPortInfo pp_info_snd_pool_find_macro = { "snd_pool_find_macro", 0x80014E64u, "ii", 'i', 32, pp_thunk_snd_pool_find_macro, 'g' };
