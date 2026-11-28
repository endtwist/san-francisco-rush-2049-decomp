/*
 * car_orient_on_path — works out a car's orientation from its route.
 *
 * Given a mode, an index, a path and a matrix, it reads the route's points (the route block, the route sets, the road descriptors, and the checkpoint
 * header cp_hdr), calls trk_surface_probe for the road under the car, and builds the heading with matrix_heading, sinf, cosf, asin_acos_kernel and
 * mat3_rot02, normalising with vec3_normalize_safe. path < 0 reads the route block, mode 0 the route set `path`, any other mode the road descriptor
 * `path`. The points are read in place from road_data_load's tables (the point table, the route lists, the branch runs; native/nat_track_b6.h)
 * and the matrix is a native f32[9].
 *
 * ROM: 0x800C46D0 (1484 bytes)
 */
#include "native/types.h"
#include "native/nat_host.h"
#include "native/nat_track_b6.h"
#include "native/nat_bounds.h"

f32 race_vec_normalize(f32 v[3]);
const CollPoly *trk_surface_probe_poly(f32 pos[3], f32 out[3], f32 mat[9]);
void pp_matrix_heading(const f32 *m, f32 *out);
void mat3_rot02(f32 sine, f32 cosine, f32 (*m)[3]);
f32 asin_acos_kernel(f32 x, s32 flag);

/* The orientation of a car on a point of a path; path < 0 reads the route block, mode 0 the route set
 * `path`, any other mode the road descriptor `path` */
void car_orient_on_path(s32 mode, s32 idx, s32 path, f32 (*m)[3])
{
    f32 v0[3];
    f32 dir[3];
    f32 probe[4];
    f32 heading[1];
    f32 ang;
    f32 s;
    f32 c;
    f32 len;

    if (path < 0) {
        const RoadPoint *p0 = road_point(idx);
        const RoadPoint *p1;

        v0[0] = (f32)p0->x;
        v0[1] = (f32)p0->y;
        v0[2] = (f32)p0->z;
        if (idx + 1 == map_net)
            p1 = road_point(NAT_AT(checkpoints, cp_hdr.loop_checkpoint).node);
        else
            p1 = road_point(idx + 1);
        dir[0] = (f32)(p1->x - p0->x);
        dir[1] = (f32)(p1->y - p0->y);
        dir[2] = (f32)(p1->z - p0->z);
    } else if (mode == 0) {
        const NlRoutePt8 *p0 = route_list_point(path, idx);
        const NlRoutePt8 *p1;

        v0[0] = (f32)p0->x;
        v0[1] = (f32)p0->y;
        v0[2] = (f32)p0->z;
        if (idx + 1 == route_count(path))
            p1 = route_list_point(path, cp_first_point(&NAT_AT(checkpoints, cp_hdr.loop_checkpoint), path));
        else
            p1 = route_list_point(path, idx + 1);
        dir[0] = (f32)(p1->x - p0->x);
        dir[1] = (f32)(p1->y - p0->y);
        dir[2] = (f32)(p1->z - p0->z);
    } else {
        RoadView road = road_view();
        const RoadBranch *br = road_branch(&road, path);
        const RoadPoint *p0 = branch_point(br, idx);
        const RoadPoint *p1;

        v0[0] = (f32)p0->x;
        v0[1] = (f32)p0->y;
        v0[2] = (f32)p0->z;
        if (idx + 1 == br->num) {
            s32 a1 = br->prev;

            if (a1 >= 0)
                p1 = branch_point(road_branch(&road, a1), br->prev_pos);
            else
                p1 = road_point(br->prev_pos);
        } else {
            p1 = branch_point(br, idx + 1);
        }
        dir[0] = (f32)p1->x - v0[0];
        dir[1] = (f32)p1->y - v0[1];
        dir[2] = (f32)p1->z - v0[2];
    }
    race_vec_normalize(dir);
    if (trk_surface_probe_poly(v0, probe, &m[0][0]) != NULL) {
        ang = asin_acos_kernel(dir[0], 0);
        if (dir[2] < 0.0f)
            ang = heading_mirror_angle - ang;
        pp_matrix_heading(&m[0][0], heading);
        s = nat_rom_sinf(ang + heading[0]);
        c = nat_rom_cosf(ang + heading[0]);
    } else {
        len = sqrtf(dir[2] * dir[2] + dir[0] * dir[0]);
        s = dir[1];
        if (dir[2] < 0.0f)
            s = -dir[1];
        m[0][0] = 1.0f;
        m[1][2] = -s;
        m[0][1] = 0.0f;
        m[0][2] = 0.0f;
        m[1][0] = 0.0f;
        m[1][1] = len;
        m[2][0] = 0.0f;
        m[2][1] = s;
        m[2][2] = len;
        s = dir[0];
        c = dir[2];
    }
    mat3_rot02(-s, c, m);
}
