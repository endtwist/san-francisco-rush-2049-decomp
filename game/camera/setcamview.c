/*
 * setcamview — per-view camera update.
 *
 * Copies the car pose into the camera record (152 bytes at 0x80150B70 + view *
 * 0x98) and runs the camera for the car's current view mode through a jump
 * table (chase, death, orbit, fixed, steady-move, backward and fixed-direction
 * cameras).
 *
 * Native: the car is a CarData, the camera record views[car->slot_35C] (its eye is pos_24, the orientation rot_0, the view matrix the three
 * vectors right / up / forward from +0x60, the smoothed point v84_84), the car's physics record cars[car->pl_car]. The jump table is a switch
 * on the car's camera mode. The camera functions are the native ones, called directly; the orientation operand of the original (the car
 * record + 0x50) is the nine floats from dr_uvs_tilt_00. The profile chain of the car's player (profile_types.h) is a parameter, which the
 * thunk builds from the player's handle word; only the steady-move camera reads it. The thread stop and start around the chase camera's
 * force average are platform calls on the game thread (0x80034840) and keep their address operand; the ray test (pos_pull_toward_target_if_blocked)
 * is a callee that keeps its registry call: its vector operand is a local the original kept in its frame. The orbit camera makes registry calls of its
 * own (sin and cos), so it is replayed under the harness too (a callee called directly cannot make registry calls: its calls are not in the log of the
 * caller) and is the direct call in the end state.
 *
 * ROM: 0x800EB028 (1640 bytes)
 *
 * dc-direct: 0x800E8CB8=render/car_matrix_frame_scale.c, 0x8008D6B0=math/mat3_copy.c, 0x8009E820=math/vec3_mul_mat3.c, 0x800EAFDC=camera/view1_suscomp_offset.c, 0x800EA108=camera/DeathCam.c, 0x800EA2DC=camera/UpdateCarObj.c, 0x800E9C70=camera/fix_camera_in_space.c, 0x800E95DC=camera/steady_move_cam.c, 0x800E8F10=camera/cam_path_follow.c, 0x800E8D50=camera/cam_view_follow.c, 0x8008D6FC=render/scene_node_pose_set.c, 0x8008B4C4=math/LookInDir.c, 0x8008B474=math/vector_copy_scale.c, 0x8008B3C8=math/vec3_length.c, 0x8008B424=math/vec3_inv_len.c, 0x800A61B0=math/mat3_mul_vec3.c, 0x800CFDEC=math/interpolate.c, 0x800E9234=camera/init_view3.c, 0x800CDE38=save/profile_view_get.c, 0x800B9338=track/path_point_next.c
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_stage.h"
#include "native/nat_bounds.h"
#include "native/profile_types.h"
#include "native/nat_thunk.h"
#include "rom_calls.h"
#undef setcamview                    /* rom_calls.h: the registry call of this function */
#undef car_matrix_frame_scale        /* the converted functions, called directly */
#undef mat3_copy
#undef vec3_mul_mat3
#undef view1_suscomp_offset
#undef DeathCam
#undef UpdateCarObj
#undef fix_camera_in_space
#undef steady_move_cam
#undef cam_path_follow

#define GAME_THREAD nat_map_n64(&unk_80034840)   /* the OSThread of the game loop (a registry operand) */

void car_matrix_frame_scale(const CarData *car, const f32 *vel, const f32 *mat);
void mat3_copy(const f32 *src, f32 *dst);
void vec3_mul_mat3(const f32 *vec, f32 *out, const f32 *mat);
f32 view1_suscomp_offset(const Car *car);
void DeathCam(const CarData *car, const f32 *pos, const f32 *uvs);
void UpdateCarObj(const CarData *car, const f32 *vel, const f32 *mat, const f32 *carpos);
void (circle_camera_around_car)(const CarData *object, const f32 *carpos, const f32 *matrix);
void fix_camera_in_space(s16 mode, const CarData *object, const f32 *carpos, const f32 *matrix);
void steady_move_cam(s16 mode, CarData *car, f32 *pos, const f32 *uvs, const ProfileOwner *owner);
void cam_path_follow(s16 update, const CarData *object, const f32 *position, const f32 *matrix);
s32 pp_pos_pull_toward_target_if_blocked(f32 *pos, const f32 *target);
void setcamview(CarData *e, const ProfileOwner *owner);

/* the eye leaves the call as the sum of the call's result and the eye (operand order: result first) */
static void eye_add(View *cam, const f32 *v)
{
    cam->pos_24[0] = v[0] + cam->pos_24[0];
    cam->pos_24[1] = v[1] + cam->pos_24[1];
    cam->pos_24[2] = v[2] + cam->pos_24[2];
}

static void eye_from_smoothed(View *cam)
{
    f32 x = cam->v84_84[0], y = cam->v84_84[1], z = cam->v84_84[2];

    cam->pos_24[0] = x;
    cam->pos_24[1] = y;
    cam->pos_24[2] = z;
}

static void eye_save(const View *cam, f32 *v)
{
    f32 x = cam->pos_24[0], y = cam->pos_24[1], z = cam->pos_24[2];

    v[0] = x;
    v[1] = y;
    v[2] = z;
}

/* the view matrix (right, up, forward: nine floats from +0x60) becomes the orientation */
static void matrix_from_view(View *cam)
{
    mat3_copy(cam->right, cam->rot_0);
}

/* pos_pull_toward_target_if_blocked @ 0x800C69C0: pulls the eye a quarter of the way toward `target` when a ray between them hits. Under the
 * harness the call is the registry call (the callee is checked on its own); `target` is then either state (the car's position) or `local`, the
 * vector the original kept in its frame (+0x4C of the 0x60-byte frame), which is written into the frame words the callee reads. */
static void pull_eye_if_blocked(View *cam, const f32 *target, int local)
{
    if (local)
        NAT_STAGE_F32V(NAT_FRAME_ADDR(0x60, 0x4C), target, 3);
    NAT_CALL((void)pos_pull_toward_target_if_blocked(nat_map_n64(cam->pos_24), local ? NAT_FRAME_ADDR(0x60, 0x4C) : nat_map_n64(target)),
             (void)pp_pos_pull_toward_target_if_blocked(cam->pos_24, target));
}

/* setcamview @ 0x800EB028 */
void setcamview(CarData *e, const ProfileOwner *owner)
{
    Car *pl = &NAT_AT(cars, e->pl_car);
    View *cam = &NAT_AT(views, e->slot_35C);
    f32 out[3];
    f32 v[3];

    cam->pos_24[0] = e->pos[0];
    cam->pos_24[1] = e->pos[1];
    cam->pos_24[2] = e->pos[2];
    cam->pos_24[1] = cam->pos_24[1] + 0.25f;
    switch ((u8)e->render_state) {
    case 0: {
        f32 h;

        car_matrix_frame_scale(e, cam->pos_24, &e->dr_uvs_tilt_00);
        v[0] = 0.0f;
        h = view1_suscomp_offset(pl);
        v[1] = h + unk_80110688;
        v[2] = unk_8011068C;
        mat3_copy(e->matrix, cam->rot_0);
        vec3_mul_mat3(v, out, cam->rot_0);
        eye_add(cam, out);
        break;
    }
    case 1: {
        f32 k, lo, hi, d, nd, y;
        vec_t *vel = &NAT_AT(vec, e->slot_35C);
        s32 lane;

        osStopThread(GAME_THREAD);
        k = unk_80124548;
        lo = unk_8012454C;
        hi = unk_80124550;
        for (lane = 0; lane < 2; lane++) {
            f32 *cf0 = lane == 0 ? &pl->peak_center_force_0_x : &pl->peak_center_force_0_z;
            f32 *cf1 = lane == 0 ? &pl->peak_center_force_1_x : &pl->peak_center_force_1_z;
            f32 *bf0 = lane == 0 ? &pl->peak_body_force_0_x : &pl->peak_body_force_0_z;
            f32 *bf1 = lane == 0 ? &pl->peak_body_force_1_x : &pl->peak_body_force_1_z;
            f32 a;

            if (hi < *cf0)
                *cf0 = hi;
            if (*cf1 < lo)
                *cf1 = lo;
            if (hi < *bf0)
                *bf0 = hi;
            if (*bf1 < lo)
                *bf1 = lo;
            v[lane * 2] = *cf0 * k;
            v[lane * 2] = v[lane * 2] + *cf1 * k;
            a = *bf0;
            *cf0 = 0.0f;
            *cf1 = 0.0f;
            v[lane * 2] = v[lane * 2] + a * k;
            v[lane * 2] = v[lane * 2] + *bf1 * k;
            *bf0 = 0.0f;
            *bf1 = 0.0f;
        }
        osStartThread(GAME_THREAD);
        d = unk_8011069C;
        nd = 1.0f - d;
        for (lane = 0; lane < 2; lane++) {
            f32 *w = lane == 0 ? &vel->x : &vel->z;
            f32 a = v[lane * 2] * nd;

            *w = a + *w * d;
        }
        vel->y = vel->y * unk_801106A0.unk_0 - cam->spring_save;
        v[0] = unk_80110690 - vel->x;
        v[1] = unk_80110694 - vel->y;
        v[2] = unk_80110698 - vel->z;
        mat3_copy(&e->dr_uvs_tilt_00, cam->rot_0);
        vec3_mul_mat3(v, out, cam->rot_0);
        y = out[1];
        if (y < 0.0f)
            cam->pos_24[1] = cam->pos_24[1] - y * unk_80124554;
        car_matrix_frame_scale(e, cam->pos_24, cam->rot_0);
        eye_add(cam, out);
        break;
    }
    case 2:
    case 3:
        eye_save(cam, v);
        View3Cam(nat_map_n64(e), nat_map_n64(cam->pos_24));
        matrix_from_view(cam);
        eye_from_smoothed(cam);
        if (pl->respawn < 0)
            pull_eye_if_blocked(cam, v, 1);
        break;
    case 10:
        eye_save(cam, v);
        UpdateCarObj(e, cam->pos_24, &e->dr_uvs_tilt_00, v);
        matrix_from_view(cam);
        eye_from_smoothed(cam);
        pull_eye_if_blocked(cam, v, 1);
        break;
    case 8:
        eye_save(cam, v);
        UpdateCarObj(e, cam->pos_24, &e->dr_uvs_tilt_00, v);
        matrix_from_view(cam);
        eye_from_smoothed(cam);
        break;
    case 4:
        DeathCam(e, cam->pos_24, &e->dr_uvs_tilt_00);
        eye_from_smoothed(cam);
        matrix_from_view(cam);
        pull_eye_if_blocked(cam, e->pos, 0);
        break;
    case 5:
        NAT_CALL(circle_camera_around_car(nat_map_n64(e), nat_map_n64(cam->pos_24), nat_map_n64(&e->dr_uvs_tilt_00)),
                 (circle_camera_around_car)(e, cam->pos_24, &e->dr_uvs_tilt_00));
        eye_from_smoothed(cam);
        matrix_from_view(cam);
        break;
    case 6:
        fix_camera_in_space(2, e, cam->pos_24, &e->dr_uvs_tilt_00);
        eye_from_smoothed(cam);
        matrix_from_view(cam);
        break;
    case 7:
        steady_move_cam(2, e, cam->pos_24, &e->dr_uvs_tilt_00, owner);
        eye_from_smoothed(cam);
        matrix_from_view(cam);
        break;
    case 9:
        cam_path_follow(2, e, cam->pos_24, &e->dr_uvs_tilt_00);
        eye_from_smoothed(cam);
        matrix_from_view(cam);
        break;
    default:
        break;
    }
}

PPRet pp_thunk_setcamview(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    CarData *e = (CarData *)nat_ptr(a[0].v.i);
    const ProfileOwner *owner = NULL;

    if (e->pl_input != NULL && e->pl_input->handle_48 != 0)
        owner = nat_profile_owner_view(nat_map_n64(e->pl_input->handle_48));
    setcamview(e, owner);
    return r;
}
const PPPortInfo pp_info_setcamview = { "setcamview", 0x800EB028u, "i", 'v', 32, pp_thunk_setcamview, 'o' };
