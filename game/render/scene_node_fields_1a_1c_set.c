/*
 * scene_node_fields_1a_1c_set — sets two data fields of a scene node.
 *
 * Stores a halfword in the node's mode (its lighting mode) and a word in its light record pointer, for scene node index (an entry of models).
 *
 * ROM: 0x800A79B8 (36 bytes)
 */
#include "native/types.h"
#include "native/nat_bounds.h"

void scene_node_fields_1a_1c_set(s32 index, s32 halfword, NodeLights *light);

void scene_node_fields_1a_1c_set(s32 index, s32 halfword, NodeLights *light)
{
    ModelRec *node = &NAT_AT(models, index);

    node->mode = (s16)halfword;
    node->light = light;
}
