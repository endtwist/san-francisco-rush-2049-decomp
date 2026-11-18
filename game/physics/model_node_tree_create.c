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
#include "state.h"
#include "rom_calls.h"
#include "records.h"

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
                if (!venue_object_spawn_node(current, parent, 0, 1, -1, 1, 0))
                    {
                        result = parent;
                        model = res_record_find_by_name(current, 0, (s8)(LD(g_lang) - 1), 1);
                        if (LD(g_gstate) & 8)
                            result = (s16)scene_node_create(model, current + 16 /*Node104.transform*/, (s16)result, pp_node_flags(current) | 3584);
                        else
                            result = (s16)scene_node_create(model, current + 16 /*Node104.transform*/, (s16)result, pp_ld_u32(current + 64 /*Node104.flags*/));
                        if (pp_ld_f32(current + 80 /*Node104.minimum*/ + 0 * 4u) != pp_ld_f32(current + 92 /*Node104.maximum*/ + 0 * 4u) || pp_ld_f32(current + 80 /*Node104.minimum*/ + 1 * 4u) != pp_ld_f32(current + 92 /*Node104.maximum*/ + 1 * 4u))
                            {
                                if (parent == -1)
                                    model_bbox_vertices(current + 80 /*Node104.minimum*/, current + 92 /*Node104.maximum*/, (s16)result);
                            }
                        if (pp_ld_s16(0x80149D90u) == -1)
                            pp_st_s16(0x80149D90u, (s16)result);
                        if (first == -1)
                            first = (s16)result;
                    }
                if (pp_ld_s16(current + 68 /*Node104.sibling*/) >= 0)
                    current = LD(scene_boxes) + (u32)pp_ld_s16(current + 68 /*Node104.sibling*/) * 104u;
                else
                    current = 0;
            }
        current = node;
        while (current)
            {
                if (pp_ld_s16(current + 70 /*Node104.child*/) >= 0)
                    pp_model_node_tree_create(LD(scene_boxes) + (u32)pp_ld_s16(current + 70 /*Node104.child*/) * 104u, first);
                first++;
                if (pp_ld_s16(current + 68 /*Node104.sibling*/) >= 0)
                    current = LD(scene_boxes) + (u32)pp_ld_s16(current + 68 /*Node104.sibling*/) * 104u;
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
        return LDR(heap_80097798_17056, n, node_flags);
    }
}
