/*
 * init_view — initialises a view's camera.
 *
 * Per view: runs init_view3, sets the view mode to 7 and calls
 * init_steady_move_cam; clears 0x801106B4[view] and 0x80110680.
 *
 * Native: the hold time of view i is cam_hold[i] (three words, 0x801106B4..0x801106BF); the fourth view's word, 0x801106C0, is also the first
 * entry of the car squash table arr_801106C0 (the table is read from index 1 on), which is where the model keeps it. A view's car is game_car[views[i].player] (the CarData holds the view slot, +0x35C, and the camera mode, +0x35D); the callees are
 * the native functions, called directly.
 *
 * ROM: 0x800FADE0 (260 bytes)
 *
 * dc-direct: 0x800E9234=camera/init_view3.c, 0x800FAD50=camera/init_steady_move_cam.c, 0x800E95DC=camera/steady_move_cam.c, 0x800E8D50=camera/cam_view_follow.c, 0x800E8CB8=render/car_matrix_frame_scale.c, 0x8008D6B0=math/mat3_copy.c, 0x8008D6FC=render/scene_node_pose_set.c, 0x8008B4C4=math/LookInDir.c, 0x8008B474=math/vector_copy_scale.c, 0x8008B3C8=math/vec3_length.c, 0x8008B424=math/vec3_inv_len.c, 0x800A61B0=math/mat3_mul_vec3.c, 0x8009E820=math/vec3_mul_mat3.c, 0x800CFDEC=math/interpolate.c, 0x800CDE38=save/profile_view_get.c
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_idx.h"
#include "rom_calls.h"
#undef init_view              /* rom_calls.h: the registry call of this function */
#undef init_view3             /* the converted functions, called directly */
#undef init_steady_move_cam

void init_view3(CarData *gc);
void init_steady_move_cam(CarData *car);
void init_view(void);

/* init_view @ 0x800FADE0 */
void init_view(void)
{
    s32 i;

    for (i = 0; i < nplayers; i++) {
        CarData *car = &NAT_AT(game_car, (u8)NAT_AT(views, i).player);

        car->slot_35C = (s8)i;
        init_view3(car);
        car->render_state = 7;
        init_steady_move_cam(car);
        if (i < 3)
            cam_hold[i].time = 0.0f;
        else
            arr_801106C0[NAT_IDX(i - 3, 124)] = 0.0f;       /* the fourth hold time is the word that starts the car squash table (see above) */
    }
    for (i = 0; i < 6; i++)
        finished[i].controller = 0;
}

PPRet pp_thunk_init_view(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    init_view();
    return r;
}
const PPPortInfo pp_info_init_view = { "init_view", 0x800FADE0u, "", 'v', 32, pp_thunk_init_view, 'g' };
