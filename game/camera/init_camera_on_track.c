/*
 * init_camera_on_track — chooses a fixed camera point ahead of a car on the track.
 *
 * Advances along the path from the car, picks a fixed camera point (a record of the track's fixed-camera table within 200 units, or a random
 * height above the path point) and calls the fixed-camera setup (fix_camera_in_space). The route points of the car's track are its route list,
 * read as the original reads them (route_list_point, native/nat_track_b6.h: the index walks route 0's count, so it can run past the car's route); the
 * fixed-camera table is the track's run of FixedCamRecord records (fixed_cam_records).
 *
 * ROM: 0x800EB690 (636 bytes)
 */
#include "native/types.h"
#include "native/nat_track_b6.h"

void fix_camera_in_space(s16 mode, const CarData *object, const f32 *carpos, const f32 *matrix);
s32 pp_pos_pull_toward_target_if_blocked(f32 *pos, const f32 *target);
s16 path_point_next(s16 point, s16 path);

/* A fixed camera point ahead of the car along its path (a table record of the track within 200 units, else a
 * random height above the path point) */
void init_camera_on_track(const CarData *object, const FixedCamRecord *table, s32 ntable)
{
    const NlRoutePt8 *ahead;
    s16 advances = (s16)((object->mph >> 6) + 4);
    s16 index = (s16)((u32)object->nav_point >> 16);         /* the high half of the car's nav_point word */
    f32 point[3];
    f32 pos[3];
    f32 mat[9];
    f32 dx, dz;
    s32 e = 0;

    while (advances >= 0) {
        index = (s16)path_point_next(index, 0);
        advances--;
    }
    ahead = route_list_point((s16)((u32)object->route >> 16), index);   /* the route: the high half of the car's route word */
    point[0] = (f32)ahead->x;
    point[1] = (f32)ahead->y;
    point[2] = (f32)ahead->z;
    if (table != NULL) {
        while (table[nat_idx(e, (u32)ntable)].position[1] != fixed_cam_table_end_y) {
            const FixedCamRecord *entry = &table[e];

            dx = entry->position[0] - point[0];
            dz = entry->position[2] - point[2];
            if (!(200.0f < sqrtf(dx * dx + dz * dz))) {
                fix_camera_in_space(entry->flag != 0 ? 1 : 0, object, entry->position, mat);
                return;
            }
            e++;
        }
    }
    seed.state = seed.state * 1103515245 + 12345;
    pos[0] = point[0];
    pos[1] = ((f32)(((s32)seed.state >> 16) & 32767) * 10.0f) / 32768.0f + (point[1] + 10.0f);
    pos[2] = point[2];
    pp_pos_pull_toward_target_if_blocked(pos, point);
    fix_camera_in_space(0, object, pos, mat);
}

/* the camera for a car: the track's fixed-camera table (track_fixed_cam_table: a run of fixed_cam_records ending at the end marker, or none), bounded
 * by the records from its first one to the end of fixed_cam_records (the callers of the game call this) */
void init_camera_on_track_for(const CarData *object)
{
    const FixedCamRecord *table = track_fixed_cam_table[nat_idx(track_index, 6)];
    s32 ntable = 0;

    if (table != NULL)
        ntable = (s32)(&fixed_cam_records[sizeof fixed_cam_records / sizeof fixed_cam_records[0]] - table);
    init_camera_on_track(object, table, ntable);
}
