/*
 * scene_node_id_set — sets the id field of a scene node.
 *
 * Stores `value` in the 16-bit id field (+20) of scene node `index`.
 *
 * ROM: 0x80090770 (44 bytes)
 */
#include "pp_rt.h"

void pp_scene_node_id_set(s16 index, u16 value);

void pp_scene_node_id_set(s16 index, u16 value)
{
    {
        pp_st_u16(0x8012E700u + (u32)index * 68u + 20 /*IndexedRecord44.value*/, value);
    }
}

PPRet pp_thunk_scene_node_id_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_scene_node_id_set((s16)a[0].v.i, (u16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_scene_node_id_set = { "scene_node_id_set", 0x80090770u, "ii", 'v', 32, pp_thunk_scene_node_id_set, 'g' };
