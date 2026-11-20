/*
 * init_camera_on_track — chooses a fixed camera point ahead of a car on the track.
 *
 * Advances along the path from the car, picks a fixed camera point (from the
 * table at 0x801108B0, or a random height) and calls the fixed-camera setup.
 *
 * ROM: 0x800EB690 (636 bytes)
 *
 * Native: the route points of the car's track and the fixed-camera table of the current track are typed views the thunk gathers (RoadPointV
 * list, Position16V list: native/nat_track_b6.h style); the callees that are not native calls stay registry calls with the locals as addresses.
 */
#include "pp_rt.h"
#include "rom_calls.h"
#undef init_camera_on_track   /* rom_calls.h: the registry call of this function */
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
    u32 point_addr, pos_addr, mat_addr, obj_addr;

    while (advances >= 0) {
        index = (s16)path_point_next(index, 0);
        advances--;
    }
    point[0] = (f32)points[nat_idx(index, (u32)npoints)].x;
    point[1] = (f32)points[nat_idx(index, (u32)npoints)].y;
    point[2] = (f32)points[nat_idx(index, (u32)npoints)].z;
    obj_addr = nat_map_n64(object);
    mat_addr = nat_local_addr(mat, sizeof mat);
    if (table != NULL) {
        while (table[nat_idx(e, (u32)ntable)].position[1] != unk_80124558) {
            const Position16V *entry = &table[e];

            dx = entry->position[0] - point[0];
            dz = entry->position[2] - point[2];
            if (!(2.0e2f < sqrtf(dx * dx + dz * dz))) {
                if (entry->flag != 0)
                    fix_camera_in_space(1, obj_addr, nat_map_n64(entry->position), mat_addr);
                else
                    fix_camera_in_space(0, obj_addr, nat_map_n64(entry->position), mat_addr);
                nat_local_release(mat);
                return;
            }
            e++;
        }
    }
    seed.unk_0_0 = seed.unk_0_0 * 1103515245 + 12345;
    pos[0] = point[0];
    pos[1] = ((f32)(((s32)seed.unk_0_0 >> 16) & 32767) * 1.0e1f) / 32768.0f + (point[1] + 1.0e1f);
    pos[2] = point[2];
    point_addr = nat_local_addr(point, sizeof point);
    pos_addr = nat_local_addr(pos, sizeof pos);
    pos_pull_toward_target_if_blocked(pos_addr, point_addr);
    fix_camera_in_space(0, obj_addr, pos_addr, mat_addr);
    nat_local_release(point);
    nat_local_release(pos);
    nat_local_release(mat);
}

PPRet pp_thunk_init_camera_on_track(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    const CarData *object = (const CarData *)nat_ptr(a[0].v.i);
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
        nat_foreign_add(taddr, 16u * (u32)ntable, table, (u32)ntable * (u32)sizeof *table, 0, 0, "camera table");
    }
    init_camera_on_track(object, points, 1024, table, ntable);
    if (table != NULL) {
        nat_foreign_remove(table);
        free(table);
    }
    free(points);
    return r;
}
const PPPortInfo pp_info_init_camera_on_track = { "init_camera_on_track", 0x800EB690u, "i", 'v', 32, pp_thunk_init_camera_on_track, 'g' };
