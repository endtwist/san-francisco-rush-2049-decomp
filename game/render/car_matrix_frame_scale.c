/*
 * car_matrix_frame_scale — poses a car's scene node from a matrix, with a y squash.
 *
 * Converts mat to a 3x3 (mat3_copy 0x8008D6B0). If the byte at 0x801613AB is
 * nonzero, the y components (elements 1, 4, 7) are multiplied by the entry of
 * the table at 0x801106C0 for that value. When the car has a scene node
 * (word at car+244 not negative) it sets the node's pose from position vel and
 * the matrix.
 *
 * ROM: 0x800E8CB8 (152 bytes)
 *
 * dc-direct: 0x8008D6B0=math/mat3_copy.c, 0x8008D6FC=render/scene_node_pose_set.c
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
#undef car_matrix_frame_scale   /* rom_calls.h: the registry call of this function */
#undef mat3_copy                /* the converted functions, called directly */
#undef scene_node_pose_set

void mat3_copy(const f32 *src, f32 *dst);
void scene_node_pose_set(s16 node, const f32 *pos, const f32 *mat);
void car_matrix_frame_scale(const CarData *car, const f32 *vel, const f32 *mat);

/* car_matrix_frame_scale @ 0x800E8CB8 */
void car_matrix_frame_scale(const CarData *car, const f32 *vel, const f32 *mat)
{
    f32 m[9];

    mat3_copy(mat, m);
    if (unk_801613AB != 0) {
        f32 k = NAT_AT(arr_801106C0, unk_801613AB);

        m[1] = m[1] * k;
        m[4] = m[4] * k;
        m[7] = m[7] * k;
    }
    if (car->model_F4 >= 0)
        scene_node_pose_set((s16)car->model_F4, vel, m);
}

PPRet pp_thunk_car_matrix_frame_scale(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    f32 vel[3], mat[9];
    u32 i;

    for (i = 0; a[1].v.i != 0 && i < 3; i++)
        vel[i] = nt_rdf(a[1].v.i + 4 * i);
    for (i = 0; i < 9; i++)
        mat[i] = nt_rdf(a[2].v.i + 4 * i);
    car_matrix_frame_scale((const CarData *)nat_ptr(a[0].v.i), a[1].v.i != 0 ? vel : NULL, mat);
    return r;
}
const PPPortInfo pp_info_car_matrix_frame_scale = { "car_matrix_frame_scale", 0x800E8CB8u, "iii", 'v', 32, pp_thunk_car_matrix_frame_scale, 'g' };
