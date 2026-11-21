/*
 * respawn_node_select — picks the track node a player respawns at.
 *
 * Register-calling-convention leaf: s0 = player record (0x808 bytes),
 * s2 and s3 = out pointers for the path index (-1 for the main path) and the
 * node index. It clobbers s1 and f20-f26 without saving them; its caller does
 * not rely on them.
 *
 * Game mode 6 draws a random start node (the LCG, seed) and walks all main-path nodes from
 * there, keeping the node whose distance to the nearest other car is greatest. Mode 5 uses the player's own
 * node (+0x7C4). Otherwise it takes the nearest main-path node (route_pts: map_net nodes of 3 x s16); for
 * modes other than 1 and 4, and a squared distance over 1600 (40 units), it also searches the side
 * paths (the 16-byte RoadBranch records of road_graph), refines the result through
 * race_branch_remap and the per-track section windows of the checkpoint rows (80 bytes, indexed by
 * +0x7E2 and +0x7E4).
 *
 * ROM: 0x800D348C (1684 bytes)
 * Native: takes the Car (cars[]) and the two result words (members or cells of the caller's frame). The route points are route_pts->pts and the side
 * paths road_graph.branches->b[k].pts (RoadPoint: x, y, z). The section windows of a checkpoint row are the halfwords from second_point
 * (cp_window below: the row's words at +0x2C + 2 * k). race_branch_remap is converted: the end state calls it directly, the harness replays the
 * registry call with the original's frame words (a 0xC8-byte frame: the path at +0x84, the node at +0x80).
 */
#include <stddef.h>
#include <stdlib.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"
#include "native/nat_bounds.h"
#include "native/nat_stage.h"
#include "native/nat_track_b6.h"
#include "native/nat_thunk_b6.h"
#include "native/nat_road_table.h"
#include "rom_calls.h"

extern void battle_player_reset(s32 player);   /* battle/battle_player_reset.c */

#undef race_branch_remap

void pp_respawn_node_select(Car *car, s32 *out_path, s32 *out_node);
s32 (race_branch_remap)(s32 node, s32 pos, s32 *out_node, s32 *out_pos, s32 stop_typed);

#define FRAME_SIZE 0xC8
#define F(off) NAT_FRAME_ADDR(FRAME_SIZE, off)
#define FRAME_S32(off) ((s32)*nat_cell(F(off)))
#define BRANCHES 1916
#define ROUTE_POINTS 816

_Static_assert(offsetof(Checkpoint, index) == offsetof(Checkpoint, raw_2E) + 4 * sizeof(s16) && offsetof(Checkpoint, raw_2E) == offsetof(Checkpoint, second_point) + sizeof(s16),
               "the section window halfwords of a checkpoint row are not consecutive");

/* the halfword at +0x2C + 2 * k of checkpoint row i: second_point (k = 0), raw_2E[k - 1] (k = 1 to 4), index (k = 5), then the cells of
 * checkpoint_cells_tail (+0x38 .., k = 6 to 14) */
static s16 cp_window(s32 i, s32 k)
{
    const Checkpoint *c = &checkpoints[nat_idx(i, 10)];

    if (k >= 0 && k <= 4)
        return cp_second_point(c, k);
    if (k == 5)
        return c->index;
    return checkpoint_cells_tail[i].cell[nat_idx(k - 6, 9)];
}

/* a word the replayed callee reads or leaves as it was is the value the original's frame held */
static void stage_s32(u32 n64, s32 v)
{
    *nat_cell(n64) = (u32)v;
    if (nat_stage_hook)
        nat_stage_hook(n64, 1);
}

static f32 dist3(const RoadPoint *n, f32 x, f32 y, f32 z)
{
    f32 dx = (f32)n->x - x;
    f32 dy = (f32)n->y - y;
    f32 dz = (f32)n->z - z;
    f32 a = dx * dx;
    f32 b = dy * dy;
    f32 s = a + b;
    f32 c = dz * dz;
    return s + c;
}

static const RoadBranch *branch_at(s32 k)
{
    return &road_graph.branches->b[nat_idx(k, BRANCHES)];
}

/* the points of a side path are a separate heap block: gathered from the state by their address (the end state indexes br->pts) */
static RoadPoint *points_gather(const RoadBranch *br)
{
    s32 n = br->num;
    u32 base = br->pts ? nat_map_n64(br->pts) : 0;
    RoadPoint *p = (RoadPoint *)calloc((size_t)(n > 0 ? n : 1), sizeof *p);
    s32 i;

    for (i = 0; i < n; i++) {
        p[i].x = nt_get_s16(base + 6u * (u32)i);
        p[i].y = nt_get_s16(base + 6u * (u32)i + 2);
        p[i].z = nt_get_s16(base + 6u * (u32)i + 4);
    }
    return p;
}

/* the main path's points (map_net of them): the block route_pts names also holds the side paths' lists (one vertex table), so it is gathered from the
 * state like them (the end state indexes route_pts->pts) */
static RoadPoint *route_gather(void)
{
    s32 n = map_net;
    u32 base = route_pts ? nat_map_n64(route_pts) : 0;
    RoadPoint *p = (RoadPoint *)calloc((size_t)(n > 0 ? n : 1), sizeof *p);
    s32 i;

    for (i = 0; i < n; i++) {
        p[i].x = nt_get_s16(base + 6u * (u32)i);
        p[i].y = nt_get_s16(base + 6u * (u32)i + 2);
        p[i].z = nt_get_s16(base + 6u * (u32)i + 4);
    }
    return p;
}

static const RoadPoint *route_point(const RoadPoint *route, s32 i)
{
    return &route[nat_idx(i, (u32)map_net)];
}

/* modes other than 5 and 6: the nearest main-path node, then the side paths and the section windows */
static void select_nearest(const Car *car, const RoadPoint *route, s32 mode, f32 f26, s32 *path, s32 *node)
{
    f32 best = f26;
    s32 t3 = map_net;
    f32 x = car->resurrect_pos_x_66C;
    f32 y = car->resurrect_pos_y_670;
    f32 z = car->resurrect_pos_z_674;
    s32 a3;
    s32 k;

    for (a3 = 0; a3 < t3; a3++) {
        f32 d = dist3(route_point(route, a3), x, y, z);

        if (d < best) {
            best = d;
            *node = a3;
        }
    }
    if (mode == 1 || mode == 4)
        return;
    if (1600.0f < best) {
        s32 t0 = road_graph.branch_count;
        s32 a1;

        for (a1 = 0; a1 < t0; a1++) {
            const RoadBranch *br = branch_at(a1);
            s32 n = br->num;
            RoadPoint *pts = points_gather(br);

            for (a3 = 0; a3 < n; a3++) {
                f32 d = dist3(&pts[a3], x, y, z);

                if (d < best) {
                    *node = a3;
                    *path = a1;
                    best = d;
                    n = br->num;
                }
            }
            free(pts);
        }
    }
    k = *path;
    if (k >= 0 && branch_at(k)->type == 0) {
        stage_s32(F(0x84), *path);
        stage_s32(F(0x80), *node);
        NAT_CALL(rom_race_branch_remap(k, (u32)*node, F(0x84), F(0x80), 1), (race_branch_remap)(k, *node, path, node, 1),
                 *path = FRAME_S32(0x84); *node = FRAME_S32(0x80));
    }
    k = *path;
    if (k >= 0 && branch_at(k)->type == 2)
        return;
    k = *path;
    if (k >= 0) {
        s32 a0 = car->last_cp;
        s32 cpa = a0;
        s32 cpn = car->next_cp;

        if (cp_window(cpa, k) >= 0) {
            s32 a2 = cp_window(cpn, k);
            s32 t7 = *node;

            if (a2 >= 0) {
                s32 v0 = cp_window(cpa, k);

                if (!(!(t7 < v0) && !(a2 < t7)) && !(a2 < v0)) {
                    const RoadBranch *br = branch_at(*path);
                    RoadPoint *pts = points_gather(br);
                    s32 lim;

                    a3 = v0;
                    best = f26;
                    do {
                        f32 d = dist3(&pts[nat_idx(a3, (u32)br->num)], x, y, z);

                        if (d < best) {
                            *node = a3;
                            best = d;
                        }
                        lim = cp_window(cpn, k);
                        a3++;
                    } while (!(lim < a3));
                    free(pts);
                }
            } else {
                s32 v0 = cp_window(cpa, k);

                if (t7 < v0)
                    *node = v0;
            }
        } else if (cp_window(cpn, k) < 0) {
            if (a0 != branch_at(k)->section) {
                *path = -1;
                *node = -1;
            }
        }
    }
    if (*path < 0) {
        s32 v0 = car->next_cp;
        s32 a0 = car->last_cp;
        s32 v1;
        s32 t7;

        if (v0 < a0)
            v1 = map_net;
        else
            v1 = checkpoints[nat_idx(v0, 10)].node;
        v0 = checkpoints[nat_idx(a0, 10)].node;
        a3 = v0;
        t7 = *node;
        if (!(t7 < v0) && t7 < v1)
            return;
        if (!(v0 < v1))
            return;
        best = f26;
        do {
            f32 d = dist3(route_point(route, a3), x, y, z);

            if (d < best) {
                best = d;
                *node = a3;
            }
            a3++;
        } while (a3 < v1);
    }
}

void pp_respawn_node_select(Car *car, s32 *out_path, s32 *out_node)
{
    s32 path = -1;
    s32 node = 0;
    f32 f26 = unk_80124180;
    s32 mode = game_mode;
    RoadPoint *route = route_gather();

    if (mode == 6) {
        s32 cnt;
        f32 f24 = 0.0f;
        f32 fc;
        s32 t5 = 0;
        f32 fr;
        f32 prod;
        f32 f0;

        NAT_CALL(pp_call_v(0x8038CA24u, "i", "func_8038CA24", 1, pp_ai((u32)(s32)car->slot_7C6)), battle_player_reset((s32)car->slot_7C6));
        cnt = map_net;
        fc = (f32)cnt;
        seed.unk_0_0 = (s32)((u32)seed.unk_0_0 * 0x41C64E6Du + 0x3039u);
        fr = (f32)((seed.unk_0_0 >> 16) & 0x7FFF);
        prod = fr * fc;
        f0 = prod / 32768.0f;
        if (cnt > 0) {
            s32 t4 = pp_f2i_s32(f0);
            s32 np = num_humans;
            s32 a3 = 0;

            do {
                s32 v0 = t4 + a3;
                s32 a2 = v0 < cnt ? v0 : v0 - cnt;
                s32 a1;
                f32 best = f26;

                a3++;
                for (a1 = 0; a1 < np; a1++) {
                    const RoadPoint *nd;
                    const Car *other;
                    f32 nx;
                    f32 nz;
                    f32 px;
                    f32 pz;
                    f32 dx;
                    f32 dz;
                    f32 a;
                    f32 b;
                    f32 d;

                    if (a1 == car->slot_7C6)
                        continue;
                    nd = route_point(route, a2);
                    nx = (f32)nd->x;
                    nz = (f32)nd->z;
                    other = &NAT_AT(cars, a1);
                    if (other->respawn >= 0) {
                        px = other->raw_660;
                        pz = other->raw_668;
                    } else {
                        px = other->RWR[0];
                        pz = other->RWR[2];
                    }
                    dx = nx - px;
                    dz = nz - pz;
                    a = dx * dx;
                    b = dz * dz;
                    d = a + b;
                    if (d < best)
                        best = d;
                }
                if (f24 < best) {
                    t5 = a2;
                    f24 = best;
                }
            } while (a3 < cnt);
        }
        node = t5;
    } else if (mode == 5) {
        node = car->path_node;
    } else {
        select_nearest(car, route, mode, f26, &path, &node);
    }
    free(route);
    *out_path = path;
    *out_node = node;
}

PPRet pp_thunk_respawn_node_select(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    nat_road_table();
    pp_respawn_node_select((Car *)nat_ptr(a[0].v.i), (s32 *)nat_ptr(a[1].v.i), (s32 *)nat_ptr(a[2].v.i));
    return r;
}
const PPPortInfo pp_info_respawn_node_select = { "respawn_node_select", 0x800D348Cu, "iii", 'v', 32, pp_thunk_respawn_node_select, 'o' };
