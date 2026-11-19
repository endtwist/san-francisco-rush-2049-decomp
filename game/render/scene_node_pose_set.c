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
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk.h"
#include "scene_native.h"
#include "rom_calls.h"
#undef scene_node_pose_set   /* rom_calls.h: the registry call of this function */
#undef mat3_copy             /* the converted function, called directly */

void mat3_copy(const f32 *src, f32 *dst);
void scene_node_pose_set(s16 node, const f32 *pos, const f32 *mat);

/* scene_node_pose_set @ 0x8008D6FC */
void scene_node_pose_set(s16 node, const f32 *pos, const f32 *mat)
{
    if (pos != NULL) {
        *scene_node_obj_f32(node, 36) = pos[0];
        *scene_node_obj_f32(node, 40) = pos[1];
        *scene_node_obj_f32(node, 44) = pos[2];
    }
    if (mat != NULL)
        mat3_copy(mat, scene_node_obj_f32(node, 0));
}

PPRet pp_thunk_scene_node_pose_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    f32 pos[3], mat[9];
    u32 i;

    for (i = 0; a[1].v.i != 0 && i < 3; i++)
        pos[i] = nt_rdf(a[1].v.i + 4 * i);
    for (i = 0; a[2].v.i != 0 && i < 9; i++)
        mat[i] = nt_rdf(a[2].v.i + 4 * i);
    scene_node_pose_set((s16)a[0].v.i, a[1].v.i != 0 ? pos : NULL, a[2].v.i != 0 ? mat : NULL);
    return r;
}
const PPPortInfo pp_info_scene_node_pose_set = { "scene_node_pose_set", 0x8008D6FCu, "iii", 'v', 32, pp_thunk_scene_node_pose_set, 'g' };
