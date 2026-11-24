/*
 * scene_node_matrix_get — returns a scene node's transform record pointer.
 *
 * Returns the obj member of scene node `arg0` (the pointer to the node's transform record: a 3x3 matrix followed by the position).
 *
 * ROM: 0x8008B3A0 (40 bytes)
 */
#include "native/types.h"
#include "native/nat_bounds.h"

Xform *scene_node_matrix_get(s16 index);

/* The node's transform: models.obj. */
Xform *scene_node_matrix_get(s16 index)
{
    return NAT_AT(models, index).obj;
}
