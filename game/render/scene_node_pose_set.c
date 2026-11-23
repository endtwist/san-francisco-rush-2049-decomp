/*
 * scene_node_pose_set — sets a scene node's position and orientation.
 *
 * Sets the pose of scene node `arg0`. A non-null `arg1` is a vec3 copied to the
 * position slot (+36..+44) of the node's transform record; a non-null `arg2` is
 * a 3x3 matrix copied into the record by 0x8008D6B0.
 *
 * ROM: 0x8008D6FC (104 bytes)
 *
 * dc-direct: 0x8008D6B0=math/mat3_copy.c
 */
#include "native/types.h"
#include "scene_native.h"

void (mat3_copy)(const f32 *src, f32 *dst);
void scene_node_pose_set(s16 node, const f32 *pos, const f32 *mat)
{
    if (pos != NULL) {
        *scene_node_obj_f32(node, 36) = pos[0];
        *scene_node_obj_f32(node, 40) = pos[1];
        *scene_node_obj_f32(node, 44) = pos[2];
    }
    if (mat != NULL)
        (mat3_copy)(mat, scene_node_obj_f32(node, 0));
}
