/*
 * fix_camera_in_space — camera view 6, a camera fixed at a point.
 *
 * For modes 0 and 1 it stores the camera position in 0x8012E638[view];
 * otherwise it points the camera at the car from that fixed point.
 *
 * ROM: 0x800E9C70 (444 bytes)
 *
 * dc-direct: 0x800E8D50=camera/cam_view_follow.c, 0x800E8CB8=render/car_matrix_frame_scale.c, 0x8008D6B0=math/mat3_copy.c, 0x8008D6FC=render/scene_node_pose_set.c, 0x8008B4C4=math/LookInDir.c, 0x8008B474=math/vector_copy_scale.c, 0x8008B3C8=math/vec3_length.c, 0x8008B424=math/vec3_inv_len.c
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
#undef fix_camera_in_space   /* rom_calls.h: the registry call of this function */
#undef cam_view_follow       /* the converted function, called directly */

void cam_view_follow(const CarData *object, const f32 *carpos, const f32 *matrix, const f32 *res);
void fix_camera_in_space(s16 mode, const CarData *object, const f32 *carpos, const f32 *matrix);

/* fix_camera_in_space @ 0x800E9C70: mode 0 and 1 fix the camera of the view at `carpos` (mode 1 keeps the distance rule below), any other mode
 * points it from there at the car at `carpos`. */
void fix_camera_in_space(s16 mode, const CarData *object, const f32 *carpos, const f32 *matrix)
{
    s8 slot = object->slot_35C;
    fixed_camera_pos_t *fixed = &NAT_AT(fixed_camera_pos, slot);
    f32 offset[3];
    f32 length;
    f32 factor;

    if (mode == 0) {
        NAT_AT(arr_8012E670, slot) = 0;
        fixed->x = carpos[0];
        fixed->y = carpos[1];
        fixed->z = carpos[2];
        return;
    }
    if (mode == 1) {
        NAT_AT(arr_8012E670, slot) = 1;
        fixed->x = carpos[0];
        fixed->y = carpos[1];
        fixed->z = carpos[2];
        return;
    }
    offset[0] = fixed->x - carpos[0];
    offset[1] = fixed->y - carpos[1];
    offset[2] = fixed->z - carpos[2];
    NAT_AT(rear_view_blend, slot).blend = 0.0f;
    if (NAT_AT(arr_8012E670, slot) != 0) {
        length = sqrtf((offset[0] * offset[0] + offset[1] * offset[1]) + offset[2] * offset[2]);
        if (length != 0.0f) {
            factor = ((length - 5.0e1f) * unk_801244D4 + 2.0e1f) / length;
            offset[0] = offset[0] * factor;
            offset[1] = offset[1] * factor;
            offset[2] = offset[2] * factor;
        }
    }
    cam_view_follow(object, carpos, matrix, offset);
}

PPRet pp_thunk_fix_camera_in_space(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    f32 carpos[3], mat[9];
    u32 i;

    for (i = 0; i < 3; i++)
        carpos[i] = nt_rdf(a[2].v.i + 4 * i);
    for (i = 0; a[3].v.i != 0 && i < 9; i++)
        mat[i] = nt_rdf(a[3].v.i + 4 * i);
    fix_camera_in_space((s16)a[0].v.i, (const CarData *)nat_ptr(a[1].v.i), carpos, a[3].v.i != 0 ? mat : NULL);
    return r;
}
const PPPortInfo pp_info_fix_camera_in_space = { "fix_camera_in_space", 0x800E9C70u, "iiii", 'v', 32, pp_thunk_fix_camera_in_space, 'g' };
