/*
 * scene_node_create_owned — creates a scene node with its owner chosen from the arguments.
 *
 * Arguments are id, layer, parent, flags, row, col and dynamic. The owner is a
 * freshly allocated transform (xform_alloc) when dynamic is nonzero; otherwise, if
 * col is -1, the fixed owner at 0x8011418C (and flag bit 128 is set); otherwise the
 * pointer from the table at 0x803B9AA0 indexed by (row / 13) * 12 + col. It then
 * returns scene_node_create(id, owner, parent, ((layer << 8) ^ 0xF00) | flags),
 * the new node index. Callers store the result as a node handle.
 *
 * ROM: 0x800AF5E0 (176 bytes)
 */
#include "pp_rt.h"

s32 pp_scene_node_create_owned(s32 id, s16 layer, s16 parent, s32 flags, s16 row, s16 col, s32 dynamic);

s32 pp_scene_node_create_owned(s32 id, s16 layer, s16 parent, s32 flags, s16 row, s16 col, s32 dynamic)
{
    {
        u32 owner;
        if (dynamic != 0)
            {
                owner = pp_call_i(0x800A7D6Cu, "", "xform_alloc", 0);
            }
        else
            if (col == -1)
                {
                    owner = 0x8011418Cu;
                    flags = flags | 128;
                }
            else
                {
                    owner = pp_ld_u32(0x803B9AA0u + (u32)(pp_div_s32(row, 13) * 12 + col) * 4u);
                }
        return (s32)pp_call_i(0x8008E26Cu, "iiii", "scene_node_create", 4, pp_ai((u32)id), pp_ai(owner), pp_ai((u32)parent), pp_ai((u32)(((layer << 8) ^ 3840) | flags)));
    }
}

PPRet pp_thunk_scene_node_create_owned(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_scene_node_create_owned((s32)a[0].v.i, (s16)a[1].v.i, (s16)a[2].v.i, (s32)a[3].v.i, (s16)a[4].v.i, (s16)a[5].v.i, (s32)a[6].v.i);
    return r;
}
const PPPortInfo pp_info_scene_node_create_owned = { "scene_node_create_owned", 0x800AF5E0u, "iiiiiii", 'i', 32, pp_thunk_scene_node_create_owned, 'o' };
