/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : audio_volume_pan
 *   ROM addr : 0x80094C28   size: 248 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/audio_volume_pan.c (byte-matched; lock src/blob/audio_volume_pan.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/save/ghost_entries_drop.c (see docs/058). */
#include "pp_rt.h"

void pp_ghost_entries_drop(u32 identifier);

/* audio_volume_pan @ 0x80094C28: mechanically ported by port.py */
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
