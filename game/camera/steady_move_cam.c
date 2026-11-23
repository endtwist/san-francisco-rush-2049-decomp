/*
 * steady_move_cam — camera view 7, the steady-move camera.
 *
 * With mode Initialize it stores the start point; otherwise it tracks the car,
 * moving the camera smoothly behind it. The camera vector at 0x801526A8[view]
 * is also written here.
 *
 * Native: the car is a CarData (view slot, camera mode, matrix, position), the per-view state is the members of steady_cam_pos (the point the
 * camera moves from), steady_cam_leg (phase), steady_cam_leg_time (time in the phase) and steady_cam_leg_length (phase lengths); the vectors the original kept
 * in its frame are locals. The profile of the car's player is the typed chain of profile_types.h, a parameter (the thunk builds it from
 * the player's handle word, as player_coin_count's does). The camera offset behind the car is the private copy of update_rear_camera that
 * DeathCam and UpdateCarObj hold too (ROM 0x800E92C8, 788 bytes); the callees are the native functions, called directly.
 *
 * ROM: 0x800E95DC (1684 bytes)
 *
 * dc-direct: 0x800E8D50=camera/cam_view_follow.c, 0x800E8CB8=render/car_matrix_frame_scale.c, 0x8008D6B0=math/mat3_copy.c, 0x8008D6FC=render/scene_node_pose_set.c, 0x8008B4C4=math/LookInDir.c, 0x8008B474=math/vector_copy_scale.c, 0x8008B3C8=math/vec3_length.c, 0x8008B424=math/vec3_inv_len.c, 0x800A61B0=math/mat3_mul_vec3.c, 0x8009E820=math/vec3_mul_mat3.c, 0x800CFDEC=math/interpolate.c, 0x800E9234=camera/init_view3.c, 0x800CDE38=save/profile_view_get.c
 */
#include <math.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/profile_types.h"
#include "native/nat_profile_view.h"
#include "native/nat_thunk.h"
#include "native/nat_bounds.h"

void cam_view_follow(const CarData *object, const f32 *carpos, const f32 *matrix, const f32 *res);
void LookInDir(const f32 *dir, f32 (*m)[3]);
void init_view3(CarData *gc);
u8 pp_profile_view_get(const ProfileOwner *owner);
void mat3_mul_vec3(const f32 *vec, f32 *out, const f32 *mat);
void vec3_mul_mat3(const f32 *vec, f32 *out, const f32 *mat);
void interpolate(const f32 *a, const f32 *b, s16 n, f32 lo, f32 hi, f32 t, f32 *out);
void steady_move_cam(s16 mode, CarData *car, f32 *pos, const f32 *uvs, const ProfileOwner *owner);

/* update_rear_camera @ 0x800E92C8 (a private copy of the camera files): the rear offset `camoff` of the car's view: at rest (speed below 100) the fixed
 * offset (0, AB, -ab) in the car's frame, above it the velocity mirrored and rescaled, blended between the two for speeds under 100; it also sets
 * the view's rear-view blend. */
static void rear_camera_offset(const CarData *car, f32 ab, f32 AB, f32 *camoff)
{
    f32 u[3];
    f32 v[3];
    f32 w[3] = { 0.0f, 0.0f, 0.0f };
    f32 A;
    f32 a;
    f32 B;
    f32 b;
    f32 fact;
    f32 magvel;
    s32 pl = car->view_slot;

    if (car->render_state == 8)
        magvel = (f32)0;
    else
        magvel = sqrtf(car->vel[0] * car->vel[0] + car->vel[2] * car->vel[2]);
    if (magvel <= 1.0e2f) {
        u[0] = 0.0f;
        u[1] = AB;
        u[2] = -ab;
        if (car->render_state == 8) {
            w[0] = u[0];
            w[1] = u[1];
            w[2] = u[2];
        } else {
            vec3_mul_mat3(u, w, car->matrix);
        }
        w[1] = fabsf(w[1]);
    }
    if (magvel > (f32)1) {
        if (car->render_state == 4) {
            u[0] = car->V[2];
            u[1] = car->V[1];
            u[2] = 0.0f;
            vec3_mul_mat3(u, v, car->matrix);
            v[0] = -v[0];
            v[2] = -v[2];
        } else {
            v[0] = car->vel[0];
            v[1] = car->vel[1];
            v[2] = car->vel[2];
            if (ab < (f32)0)
                v[1] = -v[1];
            mat3_mul_vec3(v, u, car->matrix);
            u[2] = fabsf(u[2]);
            vec3_mul_mat3(u, v, car->matrix);
            v[0] = -v[0];
            v[2] = -v[2];
        }
        fact = ab / magvel;
        v[0] = v[0] * fact;
        v[1] = v[1] * fact;
        v[2] = v[2] * fact;
        a = v[1];
        b = sqrtf(v[0] * v[0] + v[2] * v[2]);
        if (b > 0.001f) {
            A = (-a * AB) / ab;
            fact = (b - A) / b;
            v[0] = v[0] * fact;
            v[2] = v[2] * fact;
        }
        B = (b * AB) / ab;
        v[1] = fabsf(B - v[1]);
        if (magvel < 1.0e2f)
            interpolate(w, v, 3, (f32)1, 1.0e2f, magvel, v);
    } else {
        v[0] = w[0];
        v[1] = w[1];
        v[2] = w[2];
    }
    if (car->render_state == 8)
        NAT_AT(rear_view_blend, pl).blend = 0.0f;
    else if (car->render_state == 4)
        NAT_AT(rear_view_blend, pl).blend = 1.0f - magvel / 1.0e2f;
    else if (magvel < 1.0e2f)
        NAT_AT(rear_view_blend, pl).blend = 1.0f - magvel * 0.01f;
    else
        NAT_AT(rear_view_blend, pl).blend = 0.0f;
    camoff[0] = v[0];
    camoff[1] = v[1];
    camoff[2] = v[2];
}

/* steady_move_cam @ 0x800E95DC: `pos` is the view's camera position (the Initialize mode, 0, takes the start point in it and leaves it as the
 * offset from the car), `uvs` the car's orientation for cam_view_follow. Phases: 0 and 1 move the camera from `from` toward the point behind the
 * car (phase 0) or toward the rear offset (phase 1) over the time steady_cam_leg_length[phase]; 2 hands the view back to the profile's view mode. */
void steady_move_cam(s16 mode, CarData *car, f32 *pos, const f32 *uvs, const ProfileOwner *owner)
{
    s32 pl = car->view_slot;
    f32 step[3];            /* the vector of the frame's table slot of this player: where the camera is still to go */
    f32 aim[3];
    f32 rel[3];
    f32 camoff[3];
    s32 i;

    if (mode == 0) {
        NAT_AT(steady_cam_pos, pl).x = pos[0];
        NAT_AT(steady_cam_pos, pl).y = pos[1];
        NAT_AT(steady_cam_pos, pl).z = pos[2];
        for (i = 0; i < 3; i++)
            NAT_AT(views, pl).eye_smoothed[i] = pos[i];
        for (i = 0; i < 3; i++)
            pos[i] = pos[i] - car->pos[i];
        LookInDir(pos, (f32 (*)[3])NAT_AT(views, pl).right);
        NAT_AT(steady_cam_leg, pl) = 0;
        NAT_AT(steady_cam_leg_time, pl) = 0.0f;
        return;
    }
    switch (NAT_AT(steady_cam_leg, pl)) {
    case 0:
        /* the offset the call computes is not used in this phase: its effect is the rear-view blend */
        rear_camera_offset(car, NAT_AT(chase_cam_axis, pl).offset_axis_scale, NAT_AT(chase_cam, pl).offset_dir_scale, camoff);
        aim[0] = car->pos[0] - car->matrix[6] * 4.0e1f;
        aim[1] = car->pos[1] + 5.0f;
        aim[2] = car->pos[2] - car->matrix[8] * 4.0e1f;
        step[0] = aim[0] - NAT_AT(steady_cam_pos, pl).x;
        step[1] = aim[1] - NAT_AT(steady_cam_pos, pl).y;
        step[2] = aim[2] - NAT_AT(steady_cam_pos, pl).z;
        step[0] = step[0] * (NAT_AT(steady_cam_leg_time, pl) / NAT_AT(steady_cam_leg_length, NAT_AT(steady_cam_leg, pl)));
        step[1] = step[1] * (NAT_AT(steady_cam_leg_time, pl) / NAT_AT(steady_cam_leg_length, NAT_AT(steady_cam_leg, pl)));
        step[2] = step[2] * (NAT_AT(steady_cam_leg_time, pl) / NAT_AT(steady_cam_leg_length, NAT_AT(steady_cam_leg, pl)));
        break;
    case 1:
        rear_camera_offset(car, NAT_AT(chase_cam_axis, pl).offset_axis_scale, NAT_AT(chase_cam, pl).offset_dir_scale, camoff);
        aim[0] = pos[0] + camoff[0];
        aim[1] = pos[1] + camoff[1];
        aim[2] = pos[2] + camoff[2];
        step[0] = aim[0] - NAT_AT(steady_cam_pos, pl).x;
        step[1] = aim[1] - NAT_AT(steady_cam_pos, pl).y;
        step[2] = aim[2] - NAT_AT(steady_cam_pos, pl).z;
        step[0] = step[0] * (NAT_AT(steady_cam_leg_time, pl) / NAT_AT(steady_cam_leg_length, NAT_AT(steady_cam_leg, pl)));
        step[1] = step[1] * (NAT_AT(steady_cam_leg_time, pl) / NAT_AT(steady_cam_leg_length, NAT_AT(steady_cam_leg, pl)));
        step[2] = step[2] * (NAT_AT(steady_cam_leg_time, pl) / NAT_AT(steady_cam_leg_length, NAT_AT(steady_cam_leg, pl)));
        break;
    case 2:
        init_view3(car);
        if (!(gstate & 8)) {
            s32 v;

            if (owner != NULL && owner->object != NULL && owner->object->resource != NULL)
                v = (u8)pp_profile_view_get(owner);
            else
                v = 2;
            car->render_state = (s8)v;
            car->saved_render_state = (s8)v;
            if (car->render_state == 1) {
                NAT_AT(vec, car->view_slot).x = (f32)0;
                NAT_AT(vec, car->view_slot).y = (f32)0;
                NAT_AT(vec, car->view_slot).z = (f32)0;
            }
        }
        break;
    default:
        break;
    }
    if (NAT_AT(steady_cam_leg, pl) == 0 || NAT_AT(steady_cam_leg, pl) == 1) {
        aim[0] = NAT_AT(steady_cam_pos, pl).x + step[0];
        aim[1] = NAT_AT(steady_cam_pos, pl).y + step[1];
        aim[2] = NAT_AT(steady_cam_pos, pl).z + step[2];
        rel[0] = aim[0] - pos[0];
        rel[1] = aim[1] - pos[1];
        rel[2] = aim[2] - pos[2];
        NAT_AT(rear_view_blend, pl).blend = (f32)0;
        cam_view_follow(car, pos, uvs, rel);
        NAT_AT(views, pl).eye_smoothed[1] = NAT_AT(views, pl).eye_smoothed[1] + 4.0f;
        NAT_AT(steady_cam_leg_time, pl) = NAT_AT(steady_cam_leg_time, pl) + tick_dt;
        if (NAT_AT(steady_cam_leg_length, NAT_AT(steady_cam_leg, pl)) <= NAT_AT(steady_cam_leg_time, pl)) {
            NAT_AT(steady_cam_leg, pl) = (s16)(NAT_AT(steady_cam_leg, pl) + 1);
            NAT_AT(steady_cam_leg_time, pl) = 0.0f;
            NAT_AT(steady_cam_pos, pl).x = NAT_AT(views, pl).eye_smoothed[0];
            NAT_AT(steady_cam_pos, pl).y = NAT_AT(views, pl).eye_smoothed[1];
            NAT_AT(steady_cam_pos, pl).z = NAT_AT(views, pl).eye_smoothed[2];
        }
    }
}

PPRet pp_thunk_steady_move_cam(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    CarData *car = (CarData *)nat_ptr(a[1].v.i);
    f32 pos[3], uvs[9];
    const ProfileOwner *owner = NULL;
    u32 i;

    for (i = 0; i < 3; i++)
        pos[i] = nt_rdf(a[2].v.i + 4 * i);
    for (i = 0; a[3].v.i != 0 && i < 9; i++)
        uvs[i] = nt_rdf(a[3].v.i + 4 * i);
    if (car->pl_input != NULL && car->pl_input->profile != NULL)
        owner = nat_profile_owner_of(car->pl_input->profile);
    steady_move_cam((s16)a[0].v.i, car, pos, a[3].v.i != 0 ? uvs : NULL, owner);
    if (owner != NULL)
        nat_profile_owner_release(owner);
    for (i = 0; i < 3; i++)
        nt_wrf(a[2].v.i + 4 * i, pos[i]);
    return r;
}
const PPPortInfo pp_info_steady_move_cam = { "steady_move_cam", 0x800E95DCu, "iiii", 'v', 32, pp_thunk_steady_move_cam, 'g' };
