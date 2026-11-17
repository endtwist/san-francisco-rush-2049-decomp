/*
 * ghost_entries_drop — drops the ghost entry that belongs to a note id.
 *
 * Looks first in the ghost list at 0x8012E6D8 for the node whose object
 * has primary_id == `identifier`. If found, every player slot whose handle
 * is that node is cleared, the node is passed to the callee at 0x80094A54
 * and removed with list_remove. Otherwise the pending list at 0x80152020 is
 * searched for an object with secondary_id == `identifier`; that node is
 * removed with list_remove and its object pointer cleared.
 *
 * ROM: 0x80094C28 (248 bytes)
 */
#include "pp_rt.h"

void pp_ghost_entries_drop(u32 identifier);

void pp_ghost_entries_drop(u32 identifier)
{
    {
        u32 node;
        u32 pending;
        s32 i;
        for (node = pp_ld_u32(0x8012E6D8u + 8 /*List16.head*/); node != 0; node = pp_ld_u32(pp_ld_u32(node + 0 /*Handle.object*/) + 0 /*Object.next*/))
            {
                if (pp_ld_u32(pp_ld_u32(node + 0 /*Handle.object*/) + 8 /*Object.primary_id*/) == identifier)
                    {
                        for (i = 0; i < pp_ld_s16(0x8014A108u); i++)
                            {
                                if (pp_ld_u32(0x8014A118u + (u32)i * 76u + 72 /*Player76.handle*/) == node)
                                    pp_st_u32(0x8014A118u + (u32)i * 76u + 72 /*Player76.handle*/, 0);
                            }
                        pp_call_v(0x80094A54u, "i", "audio_channel_priority", 1, pp_ai(node));
                        pp_call_v(0x8009211Cu, "ii", "list_remove", 2, pp_ai(0x8012E6D8u), pp_ai(node));
                        return;
                    }
            }
        for (pending = pp_ld_u32(0x80152020u + 8 /*List16.head*/); pending != 0; pending = pp_ld_u32(pp_ld_u32(pending + 0 /*Handle.object*/) + 0 /*Object.next*/))
            {
                if (pp_ld_u32(pp_ld_u32(pending + 0 /*Handle.object*/) + 4 /*Object.secondary_id*/) == identifier)
                    {
                        pp_call_v(0x8009211Cu, "ii", "list_remove", 2, pp_ai(0x80152020u), pp_ai(pending));
                        pp_st_u32(pending + 0 /*Handle.object*/, 0);
                        return;
                    }
            }
    }
}

PPRet pp_thunk_ghost_entries_drop(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_ghost_entries_drop(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_ghost_entries_drop = { "ghost_entries_drop", 0x80094C28u, "i", 'v', 32, pp_thunk_ghost_entries_drop, 'g' };
