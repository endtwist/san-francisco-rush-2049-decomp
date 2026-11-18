/*
 * scene_node_id_set — sets the id field of a scene node.
 *
 * Stores `value` in the 16-bit id field (+20) of scene node `index`.
 *
 * ROM: 0x80090770 (44 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"

void scene_node_id_set(s16 index, u16 value);

void scene_node_id_set(s16 index, u16 value)
{
    NAT_AT(models, index).id = value;
}

PPRet pp_thunk_scene_node_id_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    scene_node_id_set((s16)a[0].v.i, (u16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_scene_node_id_set = { "scene_node_id_set", 0x80090770u, "ii", 'v', 32, pp_thunk_scene_node_id_set, 'g' };
