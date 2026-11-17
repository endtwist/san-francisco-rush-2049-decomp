/*
 * visual_show_set — shows or hides the scene node of a visual record.
 *
 * Shows (flag non-zero) or hides the scene node of a visual record: the node
 * index is the s16 at +6 of `obj`. Shows it with scene_node_show mode 0 and
 * hides it with scene_node_hide mode 1, both with mask 15. Returns `flag`.
 *
 * ROM: 0x8008B26C (72 bytes)
 */
#include "pp_rt.h"

s32 pp_visual_show_set(s32 flag, u32 obj);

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
