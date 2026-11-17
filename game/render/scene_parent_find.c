/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : scene_parent_find
 *   ROM addr : 0x800A7BF8   size: 164 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/func_800A7BF8.c (byte-matched; lock src/blob/func_800A7BF8.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/render/scene_parent_find.c (see docs/058). */
#include "pp_rt.h"

s16 pp_scene_parent_find(s16 child);

/* scene_parent_find @ 0x800A7BF8: mechanically ported by port.py */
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
