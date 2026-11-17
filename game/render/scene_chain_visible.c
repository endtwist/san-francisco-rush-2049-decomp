/*
 * scene_chain_visible — tells whether any node of a scene sibling chain is visible for a view.
 *
 * Takes a scene node (68-byte records at 0x8012E700) and a view number.
 * A node is hidden for the view when bit (8 + view) of its flags is set.
 * Walks the node and its later siblings (+24); returns 1 as soon as a node is
 * not hidden, or when the chain below a node's first child (+22) holds a
 * visible one (recursive), and 0 when the whole chain is hidden.
 *
 * ROM: 0x8009DC50 (200 bytes)
 */
#include "pp_rt.h"

s32 pp_scene_chain_visible(u32 node, s32 type);

s32 pp_scene_chain_visible(u32 node, s32 type)
{
    {
        u32 mask = (u32)(256 << (type & 31));
        while (1)
            {
                if (!(pp_ld_u32(node + 0 /*TrackNode.flags*/) & mask))
                    return 1;
                if (pp_ld_s16(node + 22 /*TrackNode.left*/) >= 0 && pp_scene_chain_visible(0x8012E700u + (u32)pp_ld_s16(node + 22 /*TrackNode.left*/) * 68u, type))
                    return 1;
                if (pp_ld_s16(node + 24 /*TrackNode.right*/) >= 0)
                    {
                        node = 0x8012E700u + (u32)pp_ld_s16(node + 24 /*TrackNode.right*/) * 68u;
                        continue;
                    }
                return 0;
            }
    }
}

PPRet pp_thunk_scene_chain_visible(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_scene_chain_visible(a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_scene_chain_visible = { "scene_chain_visible", 0x8009DC50u, "ii", 'i', 32, pp_thunk_scene_chain_visible, 'g' };
