/*
 * init_camera_on_track — chooses a fixed camera point ahead of a car on the track.
 *
 * Advances along the path from the car, picks a fixed camera point (from the
 * table at 0x801108B0, or a random height) and calls the fixed-camera setup.
 *
 * ROM: 0x800EB690 (636 bytes)
 *
 * Native: the route points of the car's track and the fixed-camera table of the current track are typed views the thunk gathers (RoadPointV
 * list, Position16V list: native/nat_track_b6.h style); fix_camera_in_space and path_point_next are direct calls on native vectors.
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_buf.h"
#include "native/nat_track_b6.h"

/* one record of a fixed-camera table (16 bytes at the address the table word holds): a flag byte and the camera position; the table ends at the
 * record whose y equals unk_80124558 */
typedef struct Position16V {
    s8 flag;
    f32 position[3];
} Position16V;

void fix_camera_in_space(s16 mode, const CarData *object, const f32 *carpos, const f32 *matrix);
s32 pp_pos_pull_toward_target_if_blocked(f32 *pos, const f32 *target);
s16 path_point_next(s16 point, s16 path);

void init_camera_on_track(const CarData *object, const RoadPointV *points, s32 npoints, const Position16V *table, s32 ntable);

/* init_camera_on_track @ 0x800EB690: a fixed camera point ahead of the car along its path (a table record of the track within 200 units, else a
 * random height above the path point) */
void init_camera_on_track(const CarData *object, const RoadPointV *points, s32 npoints, const Position16V *table, s32 ntable)
{
    s16 advances = (s16)((object->mph_F8_ >> 6) + 4);
    s16 index = (s16)((u32)object->nav_point >> 16);         /* the s16 at +0x338: the high half of the model's s32 */
    f32 point[3];
    f32 pos[3];
    f32 mat[9];
    f32 dx, dz;
    s32 e = 0;

    while (advances >= 0) {
        index = (s16)path_point_next(index, 0);
        advances--;
    }
    point[0] = (f32)points[nat_idx(index, (u32)npoints)].x;
    point[1] = (f32)points[nat_idx(index, (u32)npoints)].y;
    point[2] = (f32)points[nat_idx(index, (u32)npoints)].z;
    if (table != NULL) {
        while (table[nat_idx(e, (u32)ntable)].position[1] != unk_80124558) {
            const Position16V *entry = &table[e];

            dx = entry->position[0] - point[0];
            dz = entry->position[2] - point[2];
            if (!(2.0e2f < sqrtf(dx * dx + dz * dz))) {
                fix_camera_in_space(entry->flag != 0 ? 1 : 0, object, entry->position, mat);
                return;
            }
            e++;
        }
    }
    seed.unk_0_0 = seed.unk_0_0 * 1103515245 + 12345;
    pos[0] = point[0];
    pos[1] = ((f32)(((s32)seed.unk_0_0 >> 16) & 32767) * 1.0e1f) / 32768.0f + (point[1] + 1.0e1f);
    pos[2] = point[2];
    /* the callee names its two vectors by address (the ray cast it makes is not converted): they are mapped for the call */
    nat_local_addr(point, sizeof point);
    nat_local_addr(pos, sizeof pos);
    pp_pos_pull_toward_target_if_blocked(pos, point);
    nat_local_release(point);
    nat_local_release(pos);
    fix_camera_in_space(0, object, pos, mat);
}

/* the camera for a car: the route points and the track's camera table gathered as typed views (the callers of the game call this) */
void init_camera_on_track_for(const CarData *object)
{
    s16 track = (s16)((u32)object->route >> 16);
    RoadPointV *points = nt_get_points_stride(nt_points_addr(routes[nat_idx(track, 4)].points), 1024, 8);
    u32 taddr = arr_801108B0[nat_idx(track_index, 6)];
    Position16V *table = NULL;
    s32 ntable = 0;

    if (taddr != 0) {
        ntable = 64;
        table = (Position16V *)calloc((size_t)ntable, sizeof *table);
        for (s32 i = 0; i < ntable; i++) {
            table[i].flag = (s8)nt_get_u8(taddr + 16u * (u32)i);
            for (s32 k = 0; k < 3; k++)
                table[i].position[k] = nt_get_f32(taddr + 16u * (u32)i + 4u + 4u * (u32)k);
        }
    }
    init_camera_on_track(object, points, 1024, table, ntable);
    free(table);
    free(points);
}

PPRet pp_thunk_init_camera_on_track(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    init_camera_on_track_for((const CarData *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_init_camera_on_track = { "init_camera_on_track", 0x800EB690u, "i", 'v', 32, pp_thunk_init_camera_on_track, 'g' };
