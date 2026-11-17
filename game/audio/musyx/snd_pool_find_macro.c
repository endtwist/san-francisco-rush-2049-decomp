/*
 * snd_pool_find_macro — MusyX: finds a SoundMacro by id in the macro table
 * (table 0) of a resource pool, using snd_pool_find().
 *
 * ROM: 0x80014E64 (44 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"

u32 pp_snd_pool_find_macro(u16 id, u32 resource);

u32 pp_snd_pool_find_macro(u16 id, u32 resource)
{
    {
        return snd_pool_find(id, resource + pp_ld_u32(resource + 0 /*ResourceOffsets.offsets*/ + 0 * 4u) * 1u);
    }
}

PPRet pp_thunk_snd_pool_find_macro(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_snd_pool_find_macro((u16)a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_snd_pool_find_macro = { "snd_pool_find_macro", 0x80014E64u, "ii", 'i', 32, pp_thunk_snd_pool_find_macro, 'g' };
