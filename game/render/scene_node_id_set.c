/*
 * scene_node_id_set — sets the id field of a scene node.
 *
 * Stores `value` in the 16-bit id field (+20) of scene node `index`.
 *
 * ROM: 0x80090770 (44 bytes)
 */
#include "native/types.h"
#include "native/nat_bounds.h"

void scene_node_id_set(s16 index, u16 value);

void scene_node_id_set(s16 index, u16 value)
{
    NAT_AT(models, index).id = value;
}
