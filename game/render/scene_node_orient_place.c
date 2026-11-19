/*
 * scene_node_orient_place — orients a scene node along a direction and places it.
 *
 * Sets up the transform of scene node `idx` from a direction and a position.
 * Writes the direction (x, y, z) into the position slot (+36) of the node's
 * transform record, has 0x8008B4C4 turn it into the record's 3x3 orientation,
 * then overwrites the position slot with (nx, ny, nz).
 *
 * ROM: 0x8008B640 (92 bytes)
 *
 * dc-direct: 0x8008B4C4=math/LookInDir.c, 0x8008B474=math/vector_copy_scale.c, 0x8008B3C8=math/vec3_length.c, 0x8008B424=math/vec3_inv_len.c
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "scene_native.h"
#include "rom_calls.h"
#undef scene_node_orient_place   /* rom_calls.h: the registry call of this function */
#undef LookInDir                 /* the converted function, called directly */

void LookInDir(const f32 *dir, f32 (*m)[3]);
void scene_node_orient_place(s32 idx, f32 x, f32 y, f32 z, f32 nx, f32 ny, f32 nz);

/* scene_node_orient_place @ 0x8008B640 */
void scene_node_orient_place(s32 idx, f32 x, f32 y, f32 z, f32 nx, f32 ny, f32 nz)
{
    s16 node = (s16)idx;
    f32 dir[3];

    dir[0] = x;
    dir[1] = y;
    dir[2] = z;
    LookInDir(dir, (f32 (*)[3])scene_node_obj_f32(node, 0));
    *scene_node_obj_f32(node, 36) = nx;
    *scene_node_obj_f32(node, 40) = ny;
    *scene_node_obj_f32(node, 44) = nz;
}

PPRet pp_thunk_scene_node_orient_place(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    scene_node_orient_place((s32)a[0].v.i, a[1].v.f, a[2].v.f, a[3].v.f, a[4].v.f, a[5].v.f, a[6].v.f);
    return r;
}
const PPPortInfo pp_info_scene_node_orient_place = { "scene_node_orient_place", 0x8008B640u, "iffffff", 'v', 32, pp_thunk_scene_node_orient_place, 'g' };
