/*
 * DeathCam — camera view 4, the death and crash camera.
 *
 * Steps the camera eye toward the car through update_rear_camera, which turns
 * a rear offset (ab behind, AB above) into the car frame, blends it with the
 * car's velocity direction by speed and writes the result into the offset
 * vector camoff and a blend factor in 0x80152720[player]. This file holds a
 * private copy of update_rear_camera.
 *
 * ROM: 0x800EA108 (468 bytes)  DeathCam
 * ROM: 0x800E92C8 (788 bytes)  update_rear_camera
 *
 * dc-direct: 0x8008D6FC=render/scene_node_pose_set.c, 0x8008D6B0=math/mat3_copy.c, 0x8008B4C4=math/LookInDir.c, 0x8008B474=math/vector_copy_scale.c, 0x8008B3C8=math/vec3_length.c, 0x8008B424=math/vec3_inv_len.c, 0x800A61B0=math/mat3_mul_vec3.c, 0x8009E820=math/vec3_mul_mat3.c, 0x800CFDEC=math/interpolate.c
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
#undef DeathCam                 /* rom_calls.h: the registry call of this function */
#undef scene_node_pose_set      /* the converted functions, called directly */
#undef LookInDir
#undef mat3_mul_vec3
#undef vec3_mul_mat3
#undef interpolate
#include "rear_camera.h"

void scene_node_pose_set(s16 node, const f32 *pos, const f32 *mat);
void LookInDir(const f32 *dir, f32 (*m)[3]);
void DeathCam(const CarData *car, const f32 *pos, const f32 *uvs);

/* DeathCam @ 0x800EA108: the view's camera eye steps to the rear offset of the car; the car's scene node is posed at `pos` with `uvs`. */
void DeathCam(const CarData *car, const f32 *pos, const f32 *uvs)
{
    s32 slot = car->slot_35C;
    View *view = &NAT_AT(views, slot);
    f32 *lag = &NAT_AT(arr_80152708, slot);
    f32 camoff[3];
    f32 dir[3];
    s32 i;

    scene_node_pose_set((s16)car->model_F4, pos, uvs);
    *lag = 0.13f;
    update_rear_camera(car, (f32)30, (f32)16, camoff);
    for (i = 0; i < 3; i++)
        view->v84_84[i] = view->v84_84[i] * (1.0f - *lag) + (pos[i] + camoff[i]) * *lag;
    for (i = 0; i < 3; i++)
        dir[i] = pos[i] - view->v84_84[i];
    LookInDir(dir, (f32 (*)[3])view->right);
}

PPRet pp_thunk_DeathCam(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    f32 pos[3], uvs[9];
    u32 i;

    for (i = 0; i < 3; i++)
        pos[i] = nt_rdf(a[1].v.i + 4 * i);
    for (i = 0; a[2].v.i != 0 && i < 9; i++)
        uvs[i] = nt_rdf(a[2].v.i + 4 * i);
    DeathCam((const CarData *)nat_ptr(a[0].v.i), pos, a[2].v.i != 0 ? uvs : NULL);
    return r;
}
const PPPortInfo pp_info_DeathCam = { "DeathCam", 0x800EA108u, "iii", 'v', 32, pp_thunk_DeathCam, 'g' };
