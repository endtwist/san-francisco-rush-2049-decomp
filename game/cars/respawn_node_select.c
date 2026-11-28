/*
 * respawn_node_select -- picks the track node a player respawns at.
 *
 * Takes the Car and two result words: the path index (-1 for the main path) and the node index.
 *
 * Game mode 6 draws a random start node (the LCG, seed) and walks all main-path nodes from there, keeping the node whose distance to the nearest other
 * car is greatest. Mode 5 uses the player's own node. Otherwise it takes the nearest main-path node (route_pts->pts, map_net nodes); for modes other
 * than 1 and 4, and a squared distance over 1600 (40 units), it also searches the side paths (the RoadBranch records of road_graph.branches), refines
 * the result through race_branch_remap and the per-track section windows of the checkpoint rows (indexed by the car's last_cp and next_cp).
 *
 * The section windows of a checkpoint row are the halfwords from second_point onward (cp_window below).
 *
 * ROM: 0x800D348C
 */
#include "native/array_bounds.h"
#include "native/track_b6.h"

extern void battle_player_reset(s32 player);   /* battle/battle_player_reset.c */

void pp_respawn_node_select(Car *car, s32 *out_path, s32 *out_node);
s32 race_branch_remap(s32 node, s32 pos, s32 *out_node, s32 *out_pos, s32 stop_typed);

#define BRANCHES 1916
#define ROUTE_POINTS 816

_Static_assert(offsetof(Checkpoint, index) == offsetof(Checkpoint, second_point_rest) + 4 * sizeof(s16) && offsetof(Checkpoint, second_point_rest) == offsetof(Checkpoint, second_point) + sizeof(s16),
               "the section window halfwords of a checkpoint row are not consecutive");

/* the section window halfword k of checkpoint row i: second_point (k = 0), second_point_rest[k - 1] (k = 1 to 4), index (k = 5), then the cells of
 * checkpoint_cells_tail (k = 6 to 14) */
static s16 cp_window(s32 i, s32 k)
{
    const Checkpoint *c = &checkpoints[array_idx(i, 10)];

    if (k >= 0 && k <= 4)
        return cp_second_point(c, k);
    if (k == 5)
        return c->index;
    return checkpoint_cells_tail[i].cell[array_idx(k - 6, 9)];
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
    return &road_graph.branches->b[array_idx(k, BRANCHES)];
}

/* the main path's points: the first map_net records of route_pts->pts (the block also holds the side paths' lists, which br->pts names directly) */
static const RoadPoint *route_point(s32 i)
{
    return &ARRAY_AT(route_pts->pts, array_idx(i, (u32)map_net));
}

/* the node of the main path nearest to the car's respawn position, within the search distance `limit` */
static void nearest_main_node(f32 limit, f32 x, f32 y, f32 z, f32 *best, s32 *node)
{
    s32 i;

    *best = limit;
    for (i = 0; i < map_net; i++) {
        f32 d = dist3(route_point(i), x, y, z);

        if (d < *best) {
            *best = d;
            *node = i;
        }
    }
}

/* modes other than 5 and 6: the nearest main-path node, then the side paths and the section windows */
static void select_nearest(const Car *car, s32 mode, f32 search_dist, s32 *path, s32 *node)
{
    f32 best;
    f32 x = car->resurrect_pos_x;
    f32 y = car->resurrect_pos_y;
    f32 z = car->resurrect_pos_z;
    s32 i;
    s32 j;
    s32 k;

    nearest_main_node(search_dist, x, y, z, &best, node);
    if (mode == 1 || mode == 4)
        return;
    if (1600.0f < best) {
        for (i = 0; i < road_graph.branch_count; i++) {
            const RoadBranch *br = branch_at(i);

            for (j = 0; j < br->num; j++) {
                f32 d = dist3(&br->pts[j], x, y, z);

                if (d < best) {
                    *node = j;
                    *path = i;
                    best = d;
                }
            }
        }
    }
    k = *path;
    if (k >= 0 && branch_at(k)->type == 0)
        race_branch_remap(k, *node, path, node, 1);
    k = *path;
    if (k >= 0 && branch_at(k)->type == 2)
        return;
    k = *path;
    if (k >= 0) {
        s32 prev_cp = car->last_cp;
        s32 next_cp = car->next_cp;

        if (cp_window(prev_cp, k) >= 0) {
            s32 first = cp_window(prev_cp, k);
            s32 last = cp_window(next_cp, k);

            if (last >= 0) {
                /* the node is outside the section window of the car's checkpoints: take the nearest node inside it */
                if ((*node < first || last < *node) && first <= last) {
                    const RoadBranch *br = branch_at(*path);

                    best = search_dist;
                    for (i = first; i <= last; i++) {
                        f32 d = dist3(&br->pts[array_idx(i, (u32)br->num)], x, y, z);

                        if (d < best) {
                            *node = i;
                            best = d;
                        }
                    }
                }
            } else if (*node < first) {
                *node = first;
            }
        } else if (cp_window(next_cp, k) < 0) {
            if (prev_cp != branch_at(k)->section) {
                *path = -1;
                *node = -1;
            }
        }
    }
    if (*path < 0) {
        s32 first_node = checkpoints[array_idx(car->last_cp, 10)].node;
        s32 end_node = car->next_cp < car->last_cp ? map_net : checkpoints[array_idx(car->next_cp, 10)].node;

        /* a node inside the car's section of the main path stays; otherwise take the nearest one inside it */
        if (first_node <= *node && *node < end_node)
            return;
        if (!(first_node < end_node))
            return;
        best = search_dist;
        for (i = first_node; i < end_node; i++) {
            f32 d = dist3(route_point(i), x, y, z);

            if (d < best) {
                best = d;
                *node = i;
            }
        }
    }
}

/* the main-path node a battle player respawns at: starting from a random node, the node whose distance to the nearest other player is greatest */
static s32 select_battle_node(const Car *car, f32 search_dist)
{
    s32 count = map_net;
    s32 best_node = 0;
    f32 best_gap = 0.0f;
    f32 count_f;
    f32 rand_f;
    s32 start;
    s32 i;

    battle_player_reset((s32)car->slot);
    count_f = (f32)count;
    seed.state = (s32)((u32)seed.state * 0x41C64E6Du + 0x3039u);
    rand_f = (f32)((seed.state >> 16) & 0x7FFF);
    start = pp_f2i_s32((rand_f * count_f) / 32768.0f);
    for (i = 0; i < count; i++) {
        s32 sum = start + i;
        s32 node = sum < count ? sum : sum - count;
        f32 nearest = search_dist;
        s32 other_slot;

        for (other_slot = 0; other_slot < num_humans; other_slot++) {
            const RoadPoint *point;
            const Car *other;
            f32 other_x;
            f32 other_z;
            f32 dx;
            f32 dz;
            f32 d;

            if (other_slot == car->slot)
                continue;
            point = route_point(node);
            other = &ARRAY_AT(cars, other_slot);
            if (other->respawn >= 0) {
                other_x = other->respawn_pos_x;
                other_z = other->respawn_pos_z;
            } else {
                other_x = other->RWR[0];
                other_z = other->RWR[2];
            }
            dx = (f32)point->x - other_x;
            dz = (f32)point->z - other_z;
            d = dx * dx + dz * dz;
            if (d < nearest)
                nearest = d;
        }
        if (best_gap < nearest) {
            best_node = node;
            best_gap = nearest;
        }
    }
    return best_node;
}

void pp_respawn_node_select(Car *car, s32 *out_path, s32 *out_node)
{
    s32 path = -1;
    s32 node = 0;
    f32 search_dist = respawn_search_init_dist;
    s32 mode = game_mode;

    if (mode == 6)
        node = select_battle_node(car, search_dist);
    else if (mode == 5)
        node = car->path_node;
    else
        select_nearest(car, mode, search_dist, &path, &node);
    *out_path = path;
    *out_node = node;
}
