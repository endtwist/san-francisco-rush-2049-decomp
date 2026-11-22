/*
 * respawn — car reset and respawn.
 *
 * race_car_reset(action, index) resets one car (race_car_reset.c). Action 0 resets it in place, with
 * the camera back to the slot's setting. Any other value respawns it with the
 * replay or attract camera. Action 2 takes the car out of the race when the
 * elimination rule byte (0x80142760) is set. Otherwise the car's forces are
 * cleared and it is re-placed with race_respawn_place; the sim run flag
 * is then set.
 * race_respawn_place puts the car back on the road: it places it at its route
 * point, orients it along the path and sets its checkpoint.
 *
 * ROM: 0x800D3B28 (4700 bytes)  race_respawn_place
 *
 * race_respawn_place (ROM 0x800D3B28..0x800D4D83, 4700 bytes): puts a car back on the road. Called by race_car_reset with the car.
 *
 * Car fields: slot_7C6 the slot; resurrect_velocity the time of the last placement (0 = first placement of the race); state_6CC "reset requested";
 * index (+0x6CD); clock the car clock; raw_660 / unk_664 / raw_668 the placement position; resurrect_uvs_00 the orientation block; grid_pos_x / y / z
 * the grid offset; speed the speed after placement; last_cp / next_cp the current and next checkpoint. The record game_car[slot] holds the route
 * of the car (the high half of its route word). The slot records slots[slot] (kind 6 = battle arena: places on the arena node graph).
 *
 * Native: the cars are cars[] (Car), the records game_car[] (CarData), the arena node graph road_graph.branches (RoadBranch records; the point lists
 * behind them are heap payloads without a native object, read at the address of the list pointer), the routes routes[] (the route sets are read the
 * same way), the route points route_pts (RoutePtsBlock), the checkpoints checkpoints[] (cp_first_point / cp_second_point name the per-path elements).
 * The frame cells of the original (heading, probe, node and index results, the saved velocity, the offset vector) are locals. The converted callees
 * (syminit, respawn_node_select, car_route_marker_init, matrix_heading, mat3_rot02, mat3_copy, make_quat_from_uvs, vec3_mul_mat3) are called
 * directly, as are trk_surface_probe_at (on local copies of the position and matrix), car_orient_on_path, path_nearest_point, path_dist_to_section,
 * path_pos_advance, the ROM sin and cos and race_passed_checkpoint; the road and route views they take are gathered at the call.
 * The unsigned-byte -> float conversions of the route speed keep no +2^32 fix (a byte is never negative). The constants are the ROM's rodata floats
 * (unk_80124184 .. unk_8012419C, far_124190, maxspd) under the names of their use, the lui immediates (2.0, 3.0, 10.0, 20.0, 1.5) are literals.
 *
 * dc-direct: 0x800C4200=game/camera/trk_surface_probe.c
 */
#include <math.h>
#include <stdlib.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_buf.h"
#include "native/nat_road_table.h"
#include "native/nat_thunk_b6.h"
#include "native/nat_track_b6.h"
#include "rom_calls.h"
#include "race/race.h"
s32 pp_viDeadlinePassed(void);
#undef race_respawn_place
#undef mat3_copy
#undef matrix_heading
#undef mat3_rot02
#undef make_quat_from_uvs
#undef vec3_mul_mat3
#undef car_route_marker_init
#undef car_orient_on_path
#undef path_nearest_point
#undef path_dist_to_section
#undef path_pos_advance

void race_respawn_place(Car *car);
void race_passed_checkpoint(Car *car, f32 t);
void pp_syminit(Car *car);
void pp_respawn_node_select(Car *car, s32 *out_path, s32 *out_node);
void car_route_marker_init(const Car *car, s16 point);
void pp_matrix_heading(const f32 *m, f32 *out);
void mat3_rot02(f32 sine, f32 cosine, f32 (*m)[3]);
void mat3_copy(const f32 *src, f32 *dst);
void make_quat_from_uvs(const f32 (*m)[3], f32 *q);
void vec3_mul_mat3(const f32 *vec, f32 *out, const f32 *mat);
void car_orient_on_path(s32 mode, s32 idx, s32 path, f32 (*m)[3], const RoadPointV *route_pts, const RoadPointV *route_set, const RoadView *road);
s16 path_nearest_point(const RoadPointV *pos, const RoadPointV *points, s32 count);
s32 path_dist_to_section(const RoadView *road, s32 mode, s32 path, s32 point, s32 sec);
void path_pos_advance(const RoadView *road, s32 mode, s32 segment, s32 distance, s32 increment, s32 *out_segment, s32 *out_distance);
s32 trk_surface_probe_at(f32 pos[3], f32 out[3], f32 mat[9]);   /* camera/trk_surface_probe.c */
float nat_rom_sinf(float x);   /* libultra __sinf, __cosf (native/nat_host.c) */
float nat_rom_cosf(float x);

#define ROAD_LIST_N 256     /* the points of a road descriptor's list gathered for the orientation (the code reads the lists of other descriptors without their counts) */
#define ROUTE_SET_N 1024    /* the 8-byte points of a route set gathered for the orientation */
#define ROUTE_PTS_N 816     /* the 6-byte points of the route block (4,896 bytes) */

_Static_assert(offsetof(Car, resurrect_uvs_22) == offsetof(Car, resurrect_uvs_00) + 8 * sizeof(f32) && offsetof(Car, resurrect_uvs_12) == offsetof(Car, resurrect_uvs_00) + 5 * sizeof(f32),
               "the orientation block is not nine consecutive floats");

/* The track functions take the loaded road as gathered views (typed arrays copied from the loader-owned blob), as their registry entries gather them. */

/* the orientation of the car's block on point `idx` of path `path`: mode 0 reads the route set `path`, any other mode the arena node `path`, path < 0 the route block */
static void orient_on_path(Car *car, s32 mode, s32 idx, s32 path)
{
    RoadPointV *rpts = nt_get_points(nat_map_n64(route_pts), ROUTE_PTS_N);
    RoadPointV *set = NULL;
    RoadView road = { 0, NULL };

    if (path >= 0 && mode == 0) {
        set = nt_get_points_stride(nt_points_addr(routes[nat_idx(path, 4)].points), ROUTE_SET_N, 8);
    } else if (path >= 0) {
        s32 b;

        nt_road_gather(&road, 1, 256);
        for (b = 0; b < road.count; b++) {
            u32 lp = nt_word(nat_map_n64(road_graph.branches) + 16u * (u32)b + 12u);

            if (lp != 0) {
                free((void *)road.branch[b].points);
                road.branch[b].points = nt_get_points(lp, ROAD_LIST_N);
            }
        }
    }
    car_orient_on_path(mode, idx, path, (f32 (*)[3])&car->resurrect_uvs_00, rpts, set, &road);
    if (road.branch)
        nt_road_free(&road);
    free(set);
    free(rpts);
}

/* the point of route set 0 nearest to the point (x, y, z) */
static s16 nearest_route_point(s32 x, s32 y, s32 z)
{
    s32 count = route_count(0);
    RoadPointV pos;
    RoadPointV *pts = nt_get_points_stride(nt_points_addr(routes[nat_idx(0, 6)].points), count, 8);
    s16 found;

    pos.x = (s16)x;
    pos.y = (s16)y;
    pos.z = (s16)z;
    found = path_nearest_point(&pos, pts, count);
    free(pts);
    return found;
}

static s32 dist_to_section(s32 mode, s32 path, s32 point, s32 sec)
{
    RoadView road;
    s32 d;

    nt_road_gather(&road, 0, 256);
    d = path_dist_to_section(&road, mode, path, point, sec);
    nt_road_free(&road);
    return d;
}

static void pos_advance(s32 mode, s32 segment, s32 distance, s32 increment, s32 *out_segment, s32 *out_distance)
{
    RoadView road;

    nt_road_gather(&road, 0, 256);
    path_pos_advance(&road, mode, segment, distance, increment, out_segment, out_distance);
    nt_road_free(&road);
}

/* the rodata floats of the placement, by use */
#define ATTRACT_START_SPEED_SCALE  unk_80124184.unk_0_0_   /* attract: route speed * this / 2 */
#define DIST_SCALE_COLLIDABLE      unk_80124188.unk_0_0_   /* travel distance scale of a car that had collisions on */
#define DIST_SCALE_PLAIN           unk_8012418C            /* ... of a car that had none */
#define SETTLE_TIME_RACE           unk_80124194.unk_0_0_   /* settle time of the race modes (5, 0, 1, 3, 2) */
#define ARENA_START_SPEED_SCALE    unk_80124198.unk_0_0_   /* arena: route speed * this */
#define ROUTE_START_SPEED_SCALE    unk_8012419C.unk_0_0_   /* route: route speed * this */
#define ARENA_RELOCATE_MODE        unk_801407B0            /* nonzero: a battle car is dropped where it is */
#define MAX_START_SPEED            maxspd
#define FAR_DISTANCE               far_124190

static int mode_is(s32 m, s32 a, s32 b, s32 c, s32 d) { return m == a || m == b || m == c || m == d; }
static int mode_is3(s32 m, s32 a, s32 b, s32 c) { return m == a || m == b || m == c; }

static void zero_grid(Car *car)
{
    car->grid_pos_x = 0.0f;
    car->grid_pos_y = 0.0f;
    car->grid_pos_z = 0.0f;
}

/* the grid offset of row `row` of the table at 0x801210E8 (three floats a row) */
static const f32 *grid_row(s32 row)
{
    return &NAT_AT(grid_ofs, row).unk_0;
}

static void set_grid(Car *car, s32 row)
{
    const f32 *g = grid_row(row);

    car->grid_pos_x = g[0];
    car->grid_pos_y = g[1];
    car->grid_pos_z = g[2];
}

/* the placement position: x, y + 3.0, z */
static void place_at(Car *car, s32 x, s32 y, s32 z)
{
    car->raw_660 = (f32)x;
    car->unk_664 = (f32)y + 3.0f;
    car->raw_668 = (f32)z;
}

/* point idx of the list of an arena node: the lists are heap payloads without a native object */
static void node_point(const RoadBranch *br, s32 idx, s32 *x, s32 *y, s32 *z)
{
    u32 a = nat_map_n64(br->pts) + (u32)idx * 6u;

    *x = nt_get_s16(a);
    *y = nt_get_s16(a + 2);
    *z = nt_get_s16(a + 4);
}

/* point idx of route set `route` (8-byte entries: x, y, z, speed) */
static void route_point(s32 route, s32 idx, s32 *x, s32 *y, s32 *z)
{
    u32 a = nat_map_n64(NAT_AT(routes, route).points) + (u32)idx * 8u;

    *x = nt_get_s16(a);
    *y = nt_get_s16(a + 2);
    *z = nt_get_s16(a + 4);
}

static f32 route_speed(s32 route, s32 idx)
{
    return (f32)nt_get_u8(nat_map_n64(NAT_AT(routes, route).points) + (u32)idx * 8u + 6u);
}

/* the polygon a probe found: its flags word is the first halfword of the record the probe names */
static u16 polygon_flags(u32 poly)
{
    return (u16)(nat_peek_u32(poly & ~3u) >> (16 - 8 * (poly & 2u)));
}

static void checkpoint(Car *car)
{
    if (pp_viDeadlinePassed() == 0)
        race_passed_checkpoint(car, car->clock);
}

/* race_respawn_place @ 0x800D3B28 */
void race_respawn_place(Car *car)
{
    f32 head;
    f32 head2;
    f32 probe[4];
    s32 node;
    s32 idx;
    s32 node2;
    s32 idx2;
    f32 vec[3];
    f32 save[3];
    s32 slot = car->slot_7C6;
    s32 arena;
    s32 relocate;
    f32 placed;
    CarData *rec;
    s32 settled = 0;   /* the car was placed by the arena relocation: only the tail runs */

    if (elimination_rule != 0 && car->resurrect_velocity != 0.0f && car->state_6CC == 0)
        return;
    car->state_6CC = 0;
    arena = NAT_AT(slots, slot).kind_7 == 6;
    if (arena) {
        if (car->clock < NAT_AT(arena_last_placed, car->slot_7C6))
            NAT_AT(arena_last_placed, car->slot_7C6) = 0.0f;
    }
    relocate = 0;
    if (arena && car->index == 0 && ARENA_RELOCATE_MODE != 0) {
        f32 now = car->clock;

        if (NAT_AT(arena_last_placed, car->slot_7C6) + 2.0f < now && elimination_rule == 0) {
            relocate = 1;
            NAT_AT(arena_last_placed, car->slot_7C6) = now;
        }
    }
    placed = car->resurrect_velocity;
    car->index = 0;

    if (placed == 0.0f) {
        /* first placement of the race: keep the grid position */
        s32 mode;

        car->init_pos[0] = car->resurrect_pos_x_66C;
        car->init_pos[1] = car->resurrect_pos_y_670;
        car->init_pos[2] = car->resurrect_pos_z_674;
        mat3_copy(&car->resurrect_uvs_00, &car->inituv_0);
        mode = game_mode;
        if (mode == 6 || mode == 4 || mode == 5 || (!arena && car->camera >= 6))
            zero_grid(car);
        else
            set_grid(car, car->camera);
        car->respawn = -1;
        pp_syminit(car);
        if (gstate & 8) {
            /* attract: start at the route's speed for the current section */
            s32 route = (s16)((u32)NAT_AT(game_car, slot).route >> 16);
            s32 sec = cp_first_point(&NAT_AT(checkpoints, car->last_cp), route);
            s32 v = pp_f2i_s32(route_speed(route, sec) * ATTRACT_START_SPEED_SCALE / 2.0f);
            f32 fv;

            car->speed = v;
            fv = (f32)v;
            car->TIREV_0_z = fv;
            car->V_z_48 = fv;
            car->TIREV_1_z_A8 = (f32)v;
            car->tire0_angvel = car->TIREV_0_z / car->tire0_tradius;
            car->TIREV_2_z = (f32)v;
            car->tire1_angvel = car->TIREV_1_z_A8 / car->tire1_tradius;
            car->TIREV_3_z = (f32)v;
            car->tire2_angvel = car->TIREV_2_z / car->tire2_tradius;
            car->tire3_angvel = car->TIREV_3_z / car->tire3_tradius;
        }
        NAT_AT(cars, slot).selected = 1;
        return;
    }

    rec = &NAT_AT(game_car, slot);
    if (relocate) {
        /* arena: drop the car where it is, facing along the ground */
        u32 hit;
        s32 blocked;
        f32 s, c;
        f32 probe_pos[3];
        f32 probe_mat[9];

        car->speed = 0;
        car->raw_660 = car->RWR[0];
        car->unk_664 = car->RWR[1];
        car->raw_668 = car->RWR[2];
        pp_matrix_heading(&car->reckon_UV_00, &head);
        head = -head;
        /* the probe moves its position through four tries and writes the road matrix: both go in and come back */
        memcpy(probe_pos, &car->raw_660, sizeof probe_pos);
        memcpy(probe_mat, &car->resurrect_uvs_00, sizeof probe_mat);
        hit = (u32)trk_surface_probe_at(probe_pos, probe, probe_mat);
        memcpy(&car->raw_660, probe_pos, sizeof probe_pos);
        memcpy(&car->resurrect_uvs_00, probe_mat, sizeof probe_mat);
        if (hit) {
            if (polygon_flags(hit) & 0x2000) {
                blocked = 1;
            } else {
                pp_matrix_heading(&car->resurrect_uvs_00, &head2);
                s = nat_rom_sinf(head + head2);
                c = nat_rom_cosf(head + head2);
                mat3_rot02(-s, c, (f32 (*)[3])&car->resurrect_uvs_00);
                blocked = 0;
            }
        } else {
            s = nat_rom_sinf(head);
            c = nat_rom_cosf(head);
            /* the orientation block becomes the identity (c_identity) */
            car->resurrect_uvs_00 = 1.0f; car->resurrect_uvs_01 = 0.0f; car->resurrect_uvs_02 = 0.0f;
            car->resurrect_uvs_10 = 0.0f; car->resurrect_uvs_11 = 1.0f; car->resurrect_uvs_12 = 0.0f;
            car->resurrect_uvs_20 = 0.0f; car->resurrect_uvs_21 = 0.0f; car->resurrect_uvs_22 = 1.0f;
            mat3_rot02(-s, c, (f32 (*)[3])&car->resurrect_uvs_00);
            blocked = 0;
        }
        if (!blocked) {
            car->flags = car->flags & ~0x10u;
            car->enabled = 0;
            car->unk_664 = car->unk_664 + 10.0f;
            car->grid_pos_z = 0.0f;
            car->grid_pos_y = 0.0f;
            car->grid_pos_x = 0.0f;
            settled = 1;
        }
    }

    if (!settled) {
        f32 scale = rec->collidable_309 ? DIST_SCALE_COLLIDABLE : DIST_SCALE_PLAIN;
        s32 mode;
        f32 gap;
        f32 spd;
        s32 dist;
        s32 nxc;
        s32 on_node = 0;   /* the arena node was a spawn node: placed, only the tail runs */

        car->done_a = 0;
        rec->pl_active = car->done_a;
        car->done_b = 0;
        rec->collidable_309 = car->done_b;
        rec->collide_count_311_ = -1;
        rec->collide_state_310_ = -1;
        rec->collide_time_30C_ = car->clock;
        car->hide_car_7DF_ = 1;

        if (arena) {
            pp_respawn_node_select(car, &node, &idx);
            if (node >= 0 && nat_road_table()->b[nat_idx(node, 1916)].type == 2) {
                s32 x, y, z;

                node_point(&nat_road_table()->b[node], idx, &x, &y, &z);
                place_at(car, x, y, z);
                car->speed = 0;
                orient_on_path(car, 1, idx, node);
                car->enabled = 0;
                car->grid_pos_z = 0.0f;
                car->flags = car->flags & ~0x10u;
                car->grid_pos_y = 0.0f;
                car->grid_pos_x = 0.0f;
                on_node = 1;
            }
        } else {
            /* nearest point of the car's AI route inside the current section */
            s32 route = (s16)((u32)NAT_AT(game_car, car->slot_7C6).route >> 16);
            f32 x = car->resurrect_pos_x_66C, y = car->resurrect_pos_y_670, z = car->resurrect_pos_z_674;
            f32 best = FAR_DISTANCE;
            s32 bi = 0;
            s32 cp = car->last_cp, nx = car->next_cp;
            s32 end = nx < cp ? (s32)(u16)route_count(route) : cp_first_point(&NAT_AT(checkpoints, nx), route);
            s32 i = cp_first_point(&NAT_AT(checkpoints, cp), route);

            if (i < end) {
                for (; i < end; i++) {
                    s32 px, py, pz;
                    f32 dx, dy, dz, d;

                    route_point(route, i, &px, &py, &pz);
                    dx = (f32)px - x;
                    dy = (f32)py - y;
                    dz = (f32)pz - z;
                    d = dx * dx + dy * dy + dz * dz;
                    if (d < best) { best = d; bi = i; }
                }
            }
            node = route;
            idx = bi;
            car_route_marker_init(car, (s16)bi);
        }

        if (!on_node) {
            /* walk forward along the road from (node, idx) by the settle distance */
            car->resurrect_time = car->clock;
            mode = game_mode;
            respawn_settle_time = mode == 5 || mode == 0 || mode == 1 || mode == 3 || mode == 2 ? SETTLE_TIME_RACE : 1.5f;
            gap = car->resurrect_time - car->resurrect_velocity + respawn_settle_time;
            if (mode_is(mode, 1, 6, 4, 5) || ARENA_RELOCATE_MODE != 0) {
                car->speed = 0;
            } else if (car->speed < 0) {
                car->speed = 1;
            } else if (arena) {
                s32 px, py, pz;
                s32 sec;

                if (node >= 0) {
                    node_point(&nat_road_table()->b[nat_idx(node, 1916)], idx, &px, &py, &pz);
                } else {
                    const RoadPoint *rp = &nat_route_pts()->pts[nat_idx(idx, 816)];

                    px = rp->x;
                    py = rp->y;
                    pz = rp->z;
                }
                sec = (u32)(s32)nearest_route_point(px, py, pz);
                car->speed = pp_f2i_s32(route_speed(0, sec) * ARENA_START_SPEED_SCALE);
            } else {
                car->speed = pp_f2i_s32(route_speed(node, idx) * ROUTE_START_SPEED_SCALE);
            }
            spd = (f32)car->speed;
            if (MAX_START_SPEED < spd) {
                car->speed = 146;
                spd = (f32)146;
            }
            dist = pp_f2i_s32(spd * scale * gap / 20.0f);
            nxc = car->next_cp;
            if (cp_hdr.finish_checkpoint == nxc && total_laps == car->laps_7E8 + 1 && !mode_is(game_mode, 1, 4, 6, 5)) {
                s32 left = dist_to_section(arena, node, idx, nxc) / 2;

                if (left < dist) dist = left;        /* never past the finish line */
            }
            node2 = 0;
            idx2 = 0;
            pos_advance(arena, node, idx, dist, &node2, &idx2);
            if (node2 >= 0) {
                if (arena) {
                    s32 x, y, z;

                    node_point(&NAT_AT(nat_road_table()->b, node2), idx2, &x, &y, &z);
                    place_at(car, x, y, z);
                    if (!mode_is3(game_mode, 1, 6, 4)) {
                        s32 lim = cp_second_point(&NAT_AT(checkpoints, car->next_cp), node2);

                        if (lim >= 0 && !(idx2 < lim)) checkpoint(car);
                    }
                } else {
                    s32 cp = car->last_cp, nx = car->next_cp;
                    s32 x, y, z;

                    route_point(node2, idx2, &x, &y, &z);
                    place_at(car, x, y, z);
                    if ((nx < cp && idx2 < cp_first_point(&NAT_AT(checkpoints, cp), node2))
                        || (cp < nx && !(idx2 < cp_first_point(&NAT_AT(checkpoints, nx), node2))))
                        checkpoint(car);
                }
            } else {
                const RoadPoint *p = &NAT_AT(nat_route_pts()->pts, idx2);

                place_at(car, p->x, p->y, p->z);
                if (!mode_is3(game_mode, 1, 6, 4)) {
                    s32 cp = car->last_cp, nx = car->next_cp;

                    if ((nx < cp && idx2 < NAT_AT(checkpoints, cp).node)
                        || (cp < nx && !(idx2 < NAT_AT(checkpoints, nx).node)))
                        checkpoint(car);
                }
            }
            if (!mode_is(game_mode, 1, 6, 4, 5)) car->speed = 58;
            orient_on_path(car, arena, idx2, node2);
            if (arena) {
                s32 m;

                if (game_mode == 2) set_grid(car, 6);
                else set_grid(car, car->slot_7C6 + 6);
                m = game_mode;
                if (m != 6 && m != 4 && m != 5 && ARENA_RELOCATE_MODE == 0) {
                    vec3_mul_mat3(&car->grid_pos_x, vec, &car->resurrect_uvs_00);
                    car->raw_660 = vec[0] + car->raw_660;
                    car->unk_664 = vec[1] + car->unk_664;
                    car->raw_668 = vec[2] + car->raw_668;
                } else {
                    zero_grid(car);
                }
            }
            zero_grid(car);
        }
    }

    make_quat_from_uvs((const f32 (*)[3])&car->UV_00_2EC, car->quat_start);
    make_quat_from_uvs((const f32 (*)[3])&car->resurrect_uvs_00, car->quat_end);
    {
        /* keep the new quaternion in the same hemisphere as the old one */
        f32 diff = 0.0f, sum = 0.0f;
        s16 k;

        for (k = 0; k < 4; k = (s16)(k + 1)) {
            f32 a = car->quat_end[k], b = car->quat_start[k];

            diff += fabsf(b - a);
            sum += fabsf(a + b);
        }
        if (sum < diff)
            for (k = 0; k < 4; k = (s16)(k + 1)) car->quat_end[k] = -car->quat_end[k];
    }
    car->respawn = 0;
    mat3_copy(&car->reckon_UV_00, &car->inituv_0);
    car->init_pos[0] = car->reckonRWR[0];
    car->init_pos[1] = car->reckonRWR[1];
    car->init_pos[2] = car->reckonRWR[2];
    save[0] = car->RWV_x_220;
    save[1] = car->RWV_y;
    save[2] = car->RWV_z_228;
    pp_syminit(car);
    car->suscomp_0 = 0.0f; car->BODYFORCE_0_x = 0.0f; car->sound_flags_0 = 0; rec->sound_flags_0 = 0;
    car->sound_flags_1 = 0; car->BODYFORCE_1_x_D0 = 0.0f; car->suscomp_1_5D0 = 0.0f; rec->sound_flags_1 = 0;
    car->sound_flags_2 = 0; car->BODYFORCE_2_x = 0.0f; car->suscomp_2 = 0.0f; rec->sound_flags_2 = 0;
    car->sound_flags_3 = 0; car->BODYFORCE_3_x_E8 = 0.0f; car->suscomp_3 = 0.0f; rec->sound_flags_3 = 0;
    car->thumpflag_642_ = 0;
    car->topscrape_641 = 0;
    car->last_collision_kind = car->thumpflag_642_;
    car->RWV_x_220 = save[0];
    car->RWV_y = save[1];
    car->RWV_z_228 = save[2];
    rec->respawn_event = 1;
}

PPRet pp_thunk_race_respawn_place(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    nat_road_table();
    nat_route_pts();
    race_respawn_place((Car *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_race_respawn_place = { "race_respawn_place", 0x800D3B28u, "i", 'v', 32, pp_thunk_race_respawn_place, 'h' };
