/*
 * scene_node_free — frees a scene node, optionally with its children and later siblings.
 *
 * Arguments: node index, free-children flag, free-siblings flag. Later
 * siblings (+24) are freed first (recursively, children and siblings
 * included), then the first child chain (+22). The node is then unlinked: if
 * it is some node's first child that node takes over its sibling; otherwise
 * if it is the scene root (0x8015B254) the root moves to its sibling;
 * otherwise the previous sibling's link skips it. Its id is set to 0xFFFF and
 * its links to -1, and when it was the last record the live count at
 * 0x80156990 shrinks past trailing free records.
 *
 * ROM: 0x80090088 (416 bytes)
 */
#include "pp_rt.h"

void pp_scene_node_free(s16 idx, s32 freeChildren, s32 freeSiblings);

void pp_scene_node_free(s16 idx, s32 freeChildren, s32 freeSiblings)
{
    {
        u32 n;
        /* if (0) block dropped */
        if (freeSiblings)
            {
                n = 0x8012E700u + (u32)idx * 68u;
                if (pp_ld_s16(n + 24 /*Node.sibling*/) >= 0)
                    {
                        pp_scene_node_free(pp_ld_s16(n + 24 /*Node.sibling*/), 1, 1);
                        pp_st_s16(n + 24 /*Node.sibling*/, -1);
                    }
            }
        n = 0x8012E700u + (u32)idx * 68u;
        if (freeChildren)
            {
                if (pp_ld_s16(n + 22 /*Node.child*/) >= 0)
                    {
                        pp_scene_node_free(pp_ld_s16(n + 22 /*Node.child*/), 1, 1);
                        pp_st_s16(n + 22 /*Node.child*/, -1);
                    }
            }
        freeChildren = (s16)pp_call_i(0x8009002Cu, "i", "scene_node_find_parent", 1, pp_ai((u32)idx));
        if (freeChildren >= 0)
            {
                pp_st_s16(0x8012E700u + (u32)freeChildren * 68u + 22 /*Node.child*/, pp_ld_s16(n + 24 /*Node.sibling*/));
            }
        else
            if (idx == pp_ld_s16(0x8015B254u))
                {
                    pp_st_s16(0x8015B254u, pp_ld_s16(n + 24 /*Node.sibling*/));
                }
            else
                {
                    freeChildren = (s16)pp_call_i(0x8008FFD0u, "i", "scene_node_find_prev", 1, pp_ai((u32)idx));
                    if (freeChildren >= 0)
                        {
                            pp_st_s16(0x8012E700u + (u32)freeChildren * 68u + 24 /*Node.sibling*/, pp_ld_s16(n + 24 /*Node.sibling*/));
                        }
                }
        pp_st_u16(n + 20 /*Node.id*/, 65535);
        pp_st_s16(n + 22 /*Node.child*/, -1);
        pp_st_s16(n + 24 /*Node.sibling*/, -1);
        if (idx + 1 == pp_ld_s32(0x80156990u))
            {
                do
                    {
                        pp_st_s32(0x80156990u, pp_ld_s32(0x80156990u) - 1);
                    }
                while (pp_ld_u16(0x8012E700u + (u32)(pp_ld_s32(0x80156990u) - 1) * 68u + 20 /*Node.id*/) == 65535 && pp_ld_s32(0x80156990u) > 0);
            }
    }
}

PPRet pp_thunk_scene_node_free(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_scene_node_free((s16)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_scene_node_free = { "scene_node_free", 0x80090088u, "iii", 'v', 32, pp_thunk_scene_node_free, 'g' };
