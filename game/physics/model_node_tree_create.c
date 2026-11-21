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
 *
 * Native: the nodes are ModelNode records (venue_native.h), the node being made is kept in model_node_current, the id of the first scene node in
 * unk_80149D90.unk_0. The filter call venue_object_spawn_node is a NAT_CALL (the registry call under the harness, the direct call at the switch); the
 * scene node calls take the node's matrix and box by address.
 */
#include "pp_rt.h"
#include "rom_calls.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_stage.h"
#include "venue_native.h"

s32 (pp_res_record_find_by_name)(const u8 *name, s8 first, s8 last, s8 complain);
void (model_bbox_vertices)(const f32 *min, const f32 *max, s16 node);
s32 pp_venue_object_spawn_node(AnimScene *scene, ModelNode *model, s16 parent, const f32 *pos, s8 index, s32 place, s32 other);
void pp_model_node_tree_create(ModelNode *node, s16 parent);

#define GSTATE_ATTRACT 8u     /* game state bit 3 */
#define SCENE_FLAGS_ATTRACT 3584u

/* the node after `node` in its sibling chain, or NULL */
static ModelNode *next_sibling(const ModelNode *node)
{
    return node->sibling >= 0 ? venue_model_node(node->sibling) : NULL;
}

/* model_node_tree_create @ 0x800AC3D8 */
void pp_model_node_tree_create(ModelNode *node, s16 parent)
{
    ModelNode *current;
    s16 first = -1;

    for (current = node; current != NULL; current = next_sibling(current)) {
        s32 accepted = 0;

        model_node_current = current;
        NAT_CALL(accepted = venue_object_spawn_node(nat_map_n64(current), parent, 0, 1, -1, 1, 0),
                 accepted = pp_venue_object_spawn_node(NULL, current, parent, NULL, -1, 1, 0));
        if (!accepted) {
            s32 model = 0;
            s32 result = parent;

            NAT_CALL(model = res_record_find_by_name(nat_map_n64(current->name), 0, (s8)(lang.unk_0_0 - 1), 1),
                     model = (pp_res_record_find_by_name)(current->name, 0, (s8)(lang.unk_0_0 - 1), 1));
            if (gstate & GSTATE_ATTRACT)
                result = (s16)scene_node_create(model, nat_map_n64(&current->matrix[0]), (s16)result, (s32)(current->flags | SCENE_FLAGS_ATTRACT));
            else
                result = (s16)scene_node_create(model, nat_map_n64(&current->matrix[0]), (s16)result, (s32)current->flags);
            if (current->minimum[0] != current->maximum[0] || current->minimum[1] != current->maximum[1]) {
                if (parent == -1)
                    NAT_CALL(model_bbox_vertices(nat_map_n64(&current->minimum[0]), nat_map_n64(&current->maximum[0]), (s16)result),
                             (model_bbox_vertices)(current->minimum, current->maximum, (s16)result));
            }
            if (unk_80149D90.unk_0 == -1)
                unk_80149D90.unk_0 = (s16)result;
            if (first == -1)
                first = (s16)result;
        }
    }
    for (current = node; current != NULL; current = next_sibling(current)) {
        if (current->child >= 0)
            pp_model_node_tree_create(venue_model_node(current->child), first);
        first++;
    }
}

PPRet pp_thunk_model_node_tree_create(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_model_node_tree_create(a[0].v.i != 0 ? (ModelNode *)nat_obj_at(NAT_SID_ModelNode, a[0].v.i) : NULL, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_model_node_tree_create = { "model_node_tree_create", 0x800AC3D8u, "ii", 'v', 32, pp_thunk_model_node_tree_create, 'g' };
