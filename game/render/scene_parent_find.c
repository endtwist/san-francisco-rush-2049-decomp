/*
 * scene_parent_find — finds the parent of a scene node.
 *
 * Returns the index of the scene node that has `child` in its child chain, or
 * -1. Searches the nodes 0 to count-1 (count at 0x80156990) in order, checking
 * each node's first child and then that child's siblings.
 *
 * ROM: 0x800A7BF8 (164 bytes)
 */
#include "pp_rt.h"

s16 pp_scene_parent_find(s16 child);

s16 pp_scene_parent_find(s16 child)
{
    {
        s32 i;
        s16 search_key;
        s32 next;
        s16 first_child;
        s16 sibling;
        u32 record;
        i = 0;
        if (pp_ld_s32(0x80156990u) > 0)
            {
                search_key = child;
                do
                    {
                        record = 0x8012E700u + (u32)i * 68u;
                        first_child = pp_ld_s16(record + 22 /*SceneRecord.child*/);
                        if (search_key == first_child)
                            return (s16)i;
                        next = first_child;
                        if (first_child != -1)
                            {
                                do
                                    {
                                        sibling = pp_ld_s16(0x8012E700u + (u32)next * 68u + 24 /*SceneRecord.sibling*/);
                                        if (search_key == sibling)
                                            return (s16)i;
                                        next = sibling;
                                    }
                                while (sibling != -1);
                            }
                        i++;
                    }
                while (i < pp_ld_s32(0x80156990u));
            }
        return -1;
    }
}

PPRet pp_thunk_scene_parent_find(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_scene_parent_find((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_scene_parent_find = { "scene_parent_find", 0x800A7BF8u, "i", 'i', 16, pp_thunk_scene_parent_find, 'g' };
