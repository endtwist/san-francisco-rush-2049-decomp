/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : model_bounds_calc
 *   ROM addr : 0x8008B26C   size: 72 bytes   image: game (0x80086A50)
 *   subsystem: render
 *   source   : SFRush2049-decomp/src/blob/groups/scene_node_orient_place/group.c (byte-matched; lock src/blob/groups/scene_node_orient_place/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/render/visual_show_set.c (see docs/058). */
#include "pp_rt.h"

s32 pp_visual_show_set(s32 flag, u32 obj);

/* model_bounds_calc @ 0x8008B26C: mechanically ported by port.py */
s32 pp_visual_show_set(s32 flag, u32 obj)
{
    {
        if (flag)
            {
                pp_call_v(0x8008B0D8u, "iii", "scene_node_show", 3, pp_ai((u32)pp_ld_s16(obj + 6 /*.model*/)), pp_ai(0), pp_ai(15));
            }
        else
            {
                pp_call_v(0x8008AE8Cu, "iii", "scene_node_hide", 3, pp_ai((u32)pp_ld_s16(obj + 6 /*.model*/)), pp_ai(1), pp_ai(15));
            }
        return flag;
    }
}

PPRet pp_thunk_visual_show_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_visual_show_set((s32)a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_visual_show_set = { "visual_show_set", 0x8008B26Cu, "ii", 'i', 32, pp_thunk_visual_show_set, 'g' };
