/*
 * model_node_tree_create — creates the scene nodes for a tree of model nodes.
 *
 * The model nodes are 104-byte records in the list at [0x80149B80] linked
 * by sibling and child indices. For every node in the sibling chain that
 * the filter call accepts, it makes a scene node from the node's model
 * name with the node's transform under the given parent (the flags depend
 * on bit 8 of debug_flags), adds a bounding-box record for root-level
 * nodes whose min and max differ, remembers the first created id in
 * 0x80149D90 and returns through `first`. A second pass recurses into each
 * node's children with the node's scene id as parent. The name is the
 * original's; the function does no differential work.
 *
 * ROM: 0x800AC3D8 (648 bytes)
 */
#include "pp_rt.h"

void pp_model_node_tree_create(u32 node, s16 parent);
static u32 pp_node_flags(u32 n);


void pp_model_node_tree_create(u32 node, s16 parent)
{
    {
        u32 current;
        s16 first;
        s32 result;
        s32 model;
        first = -1;
        current = node;
        while (current)
            {
                pp_st_u32(0x80149D94u, current);
                if (!(s32)pp_call_i(0x800ABCC8u, "iiiiiii", "venue_object_spawn_node", 7, pp_ai(current), pp_ai((u32)parent), pp_ai(0), pp_ai(1), pp_ai((u32)-1), pp_ai(1), pp_ai(0)))
                    {
                        result = parent;
                        model = (s32)pp_call_i(0x80092E2Cu, "iiii", "res_record_find_by_name", 4, pp_ai(current), pp_ai(0), pp_ai((u32)(s8)(pp_ld_u8(0x80140BDCu) - 1)), pp_ai(1));
                        if (pp_ld_u32(0x801174B4u) & 8)
                            result = (s16)(s32)pp_call_i(0x8008E26Cu, "iiii", "scene_node_create", 4, pp_ai((u32)model), pp_ai(current + 16 /*Node104.transform*/), pp_ai((u32)(s16)result), pp_ai(pp_node_flags(current) | 3584));
                        else
                            result = (s16)(s32)pp_call_i(0x8008E26Cu, "iiii", "scene_node_create", 4, pp_ai((u32)model), pp_ai(current + 16 /*Node104.transform*/), pp_ai((u32)(s16)result), pp_ai(pp_ld_u32(current + 64 /*Node104.flags*/)));
                        if (pp_ld_f32(current + 80 /*Node104.minimum*/ + 0 * 4u) != pp_ld_f32(current + 92 /*Node104.maximum*/ + 0 * 4u) || pp_ld_f32(current + 80 /*Node104.minimum*/ + 1 * 4u) != pp_ld_f32(current + 92 /*Node104.maximum*/ + 1 * 4u))
                            {
                                if (parent == -1)
                                    pp_call_v(0x800A7E10u, "iii", "model_bbox_vertices", 3, pp_ai(current + 80 /*Node104.minimum*/), pp_ai(current + 92 /*Node104.maximum*/), pp_ai((u32)(s16)result));
                            }
                        if (pp_ld_s16(0x80149D90u) == -1)
                            pp_st_s16(0x80149D90u, (s16)result);
                        if (first == -1)
                            first = (s16)result;
                    }
                if (pp_ld_s16(current + 68 /*Node104.sibling*/) >= 0)
                    current = pp_ld_u32(0x80149B80u) + (u32)pp_ld_s16(current + 68 /*Node104.sibling*/) * 104u;
                else
                    current = 0;
            }
        current = node;
        while (current)
            {
                if (pp_ld_s16(current + 70 /*Node104.child*/) >= 0)
                    pp_model_node_tree_create(pp_ld_u32(0x80149B80u) + (u32)pp_ld_s16(current + 70 /*Node104.child*/) * 104u, first);
                first++;
                if (pp_ld_s16(current + 68 /*Node104.sibling*/) >= 0)
                    current = pp_ld_u32(0x80149B80u) + (u32)pp_ld_s16(current + 68 /*Node104.sibling*/) * 104u;
                else
                    current = 0;
            }
        if (parent)
            {
            }
    }
}

PPRet pp_thunk_model_node_tree_create(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_model_node_tree_create(a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_model_node_tree_create = { "model_node_tree_create", 0x800AC3D8u, "ii", 'v', 32, pp_thunk_model_node_tree_create, 'g' };

static
u32 pp_node_flags(u32 n)
{
    {
        return pp_ld_u32(n + 64 /*Node104.flags*/);
    }
}
