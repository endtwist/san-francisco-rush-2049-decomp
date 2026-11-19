/*
 * circle_camera_around_car — camera view 5, orbits the car.
 *
 * Moves the camera on a circle of radius 15 around the car, using the cosine
 * and sine of an angle driven by a timer.
 *
 * ROM: 0x800E9E2C (732 bytes)
 *
 * dc-direct: 0x800E8D50=camera/cam_view_follow.c, 0x800E8CB8=render/car_matrix_frame_scale.c, 0x8008D6B0=math/mat3_copy.c, 0x8008D6FC=render/scene_node_pose_set.c, 0x8008B4C4=math/LookInDir.c, 0x8008B474=math/vector_copy_scale.c, 0x8008B3C8=math/vec3_length.c, 0x8008B424=math/vec3_inv_len.c
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
#undef circle_camera_around_car   /* rom_calls.h: the registry call of this function */
#undef cam_view_follow            /* the converted function, called directly */

void cam_view_follow(const CarData *object, const f32 *carpos, const f32 *matrix, const f32 *res);
void circle_camera_around_car(const CarData *object, const f32 *carpos, const f32 *matrix);

/* circle_camera_around_car @ 0x800E9E2C: the finish camera of a car circles it once every 6 seconds (on the race clock, or on the clock of
 * the moment the car finished once its controller byte is 2). */
void circle_camera_around_car(const CarData *object, const f32 *carpos, const f32 *matrix)
{
    s32 slot = object->slot_35C;
    s8 car = object->pl_car;
    f32 offset[3];
    f32 ang;

    if (NAT_AT(finished, car).controller == 1 && NAT_AT(finish_cam, car).circle_clock + 1.0e1f < race_clock) {
        NAT_AT(finish_cam, car).circle_clock = race_clock;
        NAT_AT(finished, car).controller = 2;
    }
    if (NAT_AT(finished, car).controller == 2)
        ang = ((f32)pp_rem_u32(pp_f2i_u32(NAT_AT(finish_cam, car).circle_clock * 1.0e3f), 6000) * (1.0f / (f32)6000)) * 6.2831855f;
    else
        ang = ((f32)pp_rem_u32(pp_f2i_u32(race_clock * 1.0e3f), 6000) * (1.0f / (f32)6000)) * 6.2831855f;
    offset[0] = rom_cosf(ang) * 15.0f;
    offset[1] = 1.0e1f;
    offset[2] = rom_sinf(ang) * 15.0f;
    NAT_AT(rear_view_blend, slot).blend = 0.0f;
    cam_view_follow(object, carpos, matrix, offset);
}

PPRet pp_thunk_circle_camera_around_car(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    f32 carpos[3], mat[9];
    u32 i;

    for (i = 0; i < 3; i++)
        carpos[i] = nt_rdf(a[1].v.i + 4 * i);
    for (i = 0; a[2].v.i != 0 && i < 9; i++)
        mat[i] = nt_rdf(a[2].v.i + 4 * i);
    circle_camera_around_car((const CarData *)nat_ptr(a[0].v.i), carpos, a[2].v.i != 0 ? mat : NULL);
    return r;
}
const PPPortInfo pp_info_circle_camera_around_car = { "circle_camera_around_car", 0x800E9E2Cu, "iii", 'v', 32, pp_thunk_circle_camera_around_car, 'g' };
