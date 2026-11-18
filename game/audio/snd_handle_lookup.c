/*
 * snd_handle_lookup — maps a sound handle to its node.
 *
 * Sound nodes are 68 bytes each in the table whose address is stored at
 * 0x80110244. The node index is handle & mask (mask at 0x80146104); the handle
 * is valid only if the node's id (+12) still equals it. Returns the node
 * address, or 0 for a stale handle or -1.
 *
 * ROM: 0x80091BA8 (84 bytes)
 */
#include "pp_rt.h"
#include "state.h"

u32 pp_snd_handle_lookup(s32 h);

u32 pp_snd_handle_lookup(s32 h)
{
    {
        if (h == -1)
            {
                return 0;
            }
        if (pp_ld_s32(LD(snd_sources.table) + (u32)(h & LD(snd_handle.index_mask)) * 68u + 12 /*Entity.id*/) != h)
            {
                return 0;
            }
        return LD(snd_sources.table) + (u32)(h & LD(snd_handle.index_mask)) * 68u;
    }
}

PPRet pp_thunk_snd_handle_lookup(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_snd_handle_lookup((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_snd_handle_lookup = { "snd_handle_lookup", 0x80091BA8u, "i", 'i', 32, pp_thunk_snd_handle_lookup, 'g' };
