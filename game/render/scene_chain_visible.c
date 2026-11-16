/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : scene_chain_visible
 *   ROM addr : 0x8009DC50   size: 200 bytes   image: game (0x80086A50)
 *   subsystem: track
 *   source   : SFRush2049-decomp/src/blob/track_collision.c (byte-matched; lock src/blob/track_collision.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/scene_chain_visible.c (see docs/058). */
#include "pp_rt.h"

s32 pp_scene_chain_visible(u32 node, s32 type);

/* scene_chain_visible @ 0x8009DC50: mechanically ported by port.py */
s32 pp_scene_chain_visible(u32 node, s32 type)
{
    {
        u32 mask = (u32)(((u32)((256 << ((type) & 31)))));
        while (1)
            {
                if ((!((pp_ld_u32((node + 0 /*TrackNode.flags*/)) & mask))))
                    return 1;
                if (((((s32)(pp_ld_s16((node + 22 /*TrackNode.left*/)))) >= 0) && pp_scene_chain_visible((0x8012E700u + (u32)(pp_ld_s16((node + 22 /*TrackNode.left*/))) * 68u), type)))
                    return 1;
                if ((((s32)(pp_ld_s16((node + 24 /*TrackNode.right*/)))) >= 0))
                    {
                        (node = (u32)((0x8012E700u + (u32)(pp_ld_s16((node + 24 /*TrackNode.right*/))) * 68u)));
                        continue;
                    }
                return 0;
            }
    }
}

PPRet pp_thunk_scene_chain_visible(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_scene_chain_visible((u32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_scene_chain_visible = { "scene_chain_visible", 0x8009DC50u, "ii", 'i', 32, pp_thunk_scene_chain_visible, 'g' };
