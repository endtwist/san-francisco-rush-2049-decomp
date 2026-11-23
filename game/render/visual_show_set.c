/*
 * visual_show_set — shows or hides the scene node of a visual record.
 *
 * Shows (flag non-zero) or hides the scene node of a visual record: the node
 * index is the s16 at +6 of the visual record (`object` points at it). Shows it with scene_node_show mode 0 and
 * hides it with scene_node_hide mode 1, both with mask 15. Returns `flag`.
 *
 * ROM: 0x8008B26C (72 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
void scene_node_show(s32 node, s32 mode, u32 views);
void scene_node_hide(s32 node, s32 mode, u32 views);

s32 pp_visual_show_set(s32 flag, const s16 *object);

/* Native: the visual record is a sub-record of a CarSlot / CarData that the model holds only as members; the one member the function reads
 * is its scene-node handle (the s16 at +6), so it takes the pointer to that handle (as visual_part_show_set does). */
s32 pp_visual_show_set(s32 flag, const s16 *object)
{
    if (flag)
        scene_node_show(*object, 0, 15);
    else
        scene_node_hide(*object, 1, 15);
    return flag;
}

PPRet pp_thunk_visual_show_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_visual_show_set((s32)a[0].v.i, (const s16 *)nat_map_host(a[1].v.i + 6));
    return r;
}
const PPPortInfo pp_info_visual_show_set = { "visual_show_set", 0x8008B26Cu, "ii", 'i', 32, pp_thunk_visual_show_set, 'g' };
