/*
 * cam_view_follow — per-view camera: points a view at a car and sets its lag.
 *
 * When a matrix is given it applies car_matrix_frame_scale. The lag factor
 * 0x80152708[slot] is 0 when the car status (s16 at 0x8014A914 + 2056 * car) is
 * non-negative, otherwise 0.6 times the blend 0x80152720[slot]; it is then
 * scaled by 0.75, 0.6 or 0.5 for quality values 3, 4 and 5 (0x8002EB98). The
 * camera position (+132 of the 152-byte camera at 0x80150B70) moves toward its
 * target and the view direction (the vector to the car) is normalised into the
 * camera matrix at +96.
 *
 * ROM: 0x800E8D50 (448 bytes)
 *
 * dc-direct: 0x800E8CB8=render/car_matrix_frame_scale.c, 0x8008D6B0=math/mat3_copy.c, 0x8008D6FC=render/scene_node_pose_set.c, 0x8008B4C4=math/LookInDir.c, 0x8008B474=math/vector_copy_scale.c, 0x8008B3C8=math/vec3_length.c, 0x8008B424=math/vec3_inv_len.c
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
#undef cam_view_follow          /* rom_calls.h: the registry call of this function */
#undef car_matrix_frame_scale   /* the converted functions, called directly */
#undef LookInDir

void car_matrix_frame_scale(const CarData *car, const f32 *vel, const f32 *mat);
void LookInDir(const f32 *dir, f32 (*m)[3]);
void cam_view_follow(const CarData *object, const f32 *carpos, const f32 *matrix, const f32 *res);

/* cam_view_follow @ 0x800E8D50: the camera of view `object->slot_35C` follows the car at `carpos`; `res` is an offset of the target. */
void cam_view_follow(const CarData *object, const f32 *carpos, const f32 *matrix, const f32 *res)
{
    s32 slot = object->slot_35C;
    View *view = &NAT_AT(views, slot);
    f32 *lag = &NAT_AT(arr_80152708, slot);
    f32 dir[3];
    s32 i;

    if (matrix != NULL)
        car_matrix_frame_scale(object, carpos, matrix);
    if (NAT_AT(cars, object->pl_car).respawn >= 0) {
        *lag = 0.0f;
    } else {
        *lag = NAT_AT(rear_view_blend, slot).blend * 0.6f;
        if (ticks_02EB98 == 3)
            *lag = *lag * 0.75f;
        else if (ticks_02EB98 == 4)
            *lag = *lag * 0.6f;
        else if (ticks_02EB98 == 5)
            *lag = *lag * 0.5f;
    }
    for (i = 0; i < 3; i++) {
        view->v84_84[i] = view->v84_84[i] * *lag + (carpos[i] + res[i]) * (1.0f - *lag);
        dir[i] = carpos[i] - view->v84_84[i];
    }
    LookInDir(dir, (f32 (*)[3])view->right);
}

PPRet pp_thunk_cam_view_follow(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    f32 carpos[3], mat[9], res[3];
    u32 i;

    for (i = 0; i < 3; i++) {
        carpos[i] = nt_rdf(a[1].v.i + 4 * i);
        res[i] = nt_rdf(a[3].v.i + 4 * i);
    }
    for (i = 0; a[2].v.i != 0 && i < 9; i++)
        mat[i] = nt_rdf(a[2].v.i + 4 * i);
    cam_view_follow((const CarData *)nat_ptr(a[0].v.i), carpos, a[2].v.i != 0 ? mat : NULL, res);
    return r;
}
const PPPortInfo pp_info_cam_view_follow = { "cam_view_follow", 0x800E8D50u, "iiii", 'v', 32, pp_thunk_cam_view_follow, 'g' };
