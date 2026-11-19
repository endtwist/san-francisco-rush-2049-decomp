/*
 * cam_path_follow — camera mode that follows a route point ahead of the car.
 *
 * With update == 0 it initialises the slot's route position (s16 0x801391E8 and
 * 0x80138668, track 0x80138878, timers 0x801392B8 and 0x80139308). Otherwise
 * it advances along the path points (path_point_next, 8-byte points at
 * 0x8012E5E8) by a distance that depends on elapsed time and car speed, raises
 * the target 10 units, subtracts the camera position and calls cam_view_follow
 * with the resulting vector. The blend 0x80152720[slot] is zeroed.
 *
 * ROM: 0x800E8F10 (804 bytes)
 *
 * dc-direct: 0x800E8D50=camera/cam_view_follow.c, 0x800E8CB8=render/car_matrix_frame_scale.c, 0x8008D6B0=math/mat3_copy.c, 0x8008D6FC=render/scene_node_pose_set.c, 0x8008B4C4=math/LookInDir.c, 0x8008B474=math/vector_copy_scale.c, 0x8008B3C8=math/vec3_length.c, 0x8008B424=math/vec3_inv_len.c, 0x800B9338=track/path_point_next.c
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk.h"
#include "native/nat_bounds.h"
#include "native/nat_idx.h"
#include "native/nat_track_b6.h"
#include "rom_calls.h"
#undef cam_path_follow   /* rom_calls.h: the registry call of this function */
#undef cam_view_follow   /* the converted functions, called directly */
#undef path_point_next

void cam_view_follow(const CarData *object, const f32 *carpos, const f32 *matrix, const f32 *res);
s16 path_point_next(s16 point, s16 path);
void cam_path_follow(s16 update, const CarData *object, const f32 *position, const f32 *matrix);

/* cam_path_follow @ 0x800E8F10: the camera of a view follows a point that runs along the car's route. Per view slot the state is the route point
 * the follow point is past (arr_801391E8), the route (arr_80138878), the race clock it started at (arr_801392B8) and the distance it has
 * covered since the last point (arr_80139308). The route's points are the loader-owned list behind routes[track].points (8 bytes each). */
void cam_path_follow(s16 update, const CarData *object, const f32 *position, const f32 *matrix)
{
    s8 slot = object->slot_35C;

    if (!update) {
        s16 start = (s16)pp_f2i_s32(position[0]);

        NAT_AT(arr_801391E8, slot) = start;
        NAT_AT(arr_80138668, slot) = start;
        NAT_AT(arr_80138878, slot) = (s16)((u32)object->route >> 16);          /* the route: the high half of the word at +0x33C */
        NAT_AT(arr_801392B8, slot) = race_clock;
        NAT_AT(arr_80139308, slot) = 0.0f;
    } else {
        s16 track;
        s16 previous;
        s32 next;
        f32 amount;
        f32 length;
        f32 step[3];
        f32 target[3];
        s32 count;
        RoadPointV *pts;

        if (NAT_AT(arr_801392B8, slot) > race_clock)
            NAT_AT(arr_801392B8, slot) = 0.0f;
        track = NAT_AT(arr_80138878, slot);
        count = route_count(track);
        pts = nt_get_points_stride(nt_points_addr(routes[nat_idx(track, 6)].points), count, 8);
        amount = (race_clock - NAT_AT(arr_801392B8, slot)) * (1.0e2f + (f32)((s16)((u32)object->mph_F8 >> 16) >> 2) * 1.4666667f) - NAT_AT(arr_80139308, slot);
        for (previous = NAT_AT(arr_801391E8, slot); ; ) {
            next = (s16)path_point_next(previous, track);
            step[0] = (f32)(pts[nat_idx(next, (u32)count)].x - pts[nat_idx(previous, (u32)count)].x);
            step[1] = (f32)(pts[nat_idx(next, (u32)count)].y - pts[nat_idx(previous, (u32)count)].y);
            step[2] = (f32)(pts[nat_idx(next, (u32)count)].z - pts[nat_idx(previous, (u32)count)].z);
            length = sqrtf((step[0] * step[0] + step[1] * step[1]) + step[2] * step[2]);
            if (length <= amount) {
                NAT_AT(arr_80139308, slot) = NAT_AT(arr_80139308, slot) + length;
                previous = (s16)next;
                NAT_AT(arr_801391E8, slot) = (s16)next;
                amount = amount - length;
            } else {
                target[0] = (amount / length) * step[0] + (f32)(s32)pts[nat_idx(previous, (u32)count)].x;
                target[1] = (amount / length) * step[1] + (f32)(s32)pts[nat_idx(previous, (u32)count)].y;
                target[2] = (amount / length) * step[2] + (f32)(s32)pts[nat_idx(previous, (u32)count)].z;
                break;
            }
        }
        free(pts);
        target[1] = target[1] + 1.0e1f;
        target[0] = target[0] - position[0];
        target[1] = target[1] - position[1];
        target[2] = target[2] - position[2];
        NAT_AT(rear_view_blend, slot).blend = 0.0f;
        cam_view_follow(object, position, matrix, target);
    }
}

PPRet pp_thunk_cam_path_follow(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    f32 position[3], mat[9];
    u32 i;

    for (i = 0; i < 3; i++)
        position[i] = nt_rdf(a[2].v.i + 4 * i);
    for (i = 0; a[3].v.i != 0 && i < 9; i++)
        mat[i] = nt_rdf(a[3].v.i + 4 * i);
    cam_path_follow((s16)a[0].v.i, (const CarData *)nat_ptr(a[1].v.i), position, a[3].v.i != 0 ? mat : NULL);
    return r;
}
const PPPortInfo pp_info_cam_path_follow = { "cam_path_follow", 0x800E8F10u, "iiii", 'v', 32, pp_thunk_cam_path_follow, 'g' };
