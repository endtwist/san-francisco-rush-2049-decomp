/*
 * road_data_load — parses the road-graph data of a loaded track.
 *
 * With no_hud clear it reads the road section of the track blob: a header (map_net, the branch count and the bytes after it), the branch
 * records (their position is saved in road_branch_table_pos), a vertex count followed by the point array (track_vertex_table, also route_pts),
 * the per-branch point runs (each branch record gets the position of its point run), and four route lists with a short header each (copied to
 * routes[], counts to route_point_counts, data positions to route_data_pos). Either way it ends by calling gate_cross_indices_update(-1),
 * road_graph_link_build, track_bounds_compute and gate_path_lengths_compute.
 *
 * gate_path_lengths_compute (static) walks the checkpoint sections in loop order and sums segment lengths along the route-0 point list (sqrt of
 * the squared s16 deltas divided by a per-segment weight byte times the constant route_speed_scale), storing the sums as s16 in timer_a and
 * timer_b of each section; it then sets cp_hdr.start_time to the first section's timer_a plus 10 and adds a share (the timer_b values summed,
 * divided by 30) to it and to the finish section's timer_b. point_next returns the point after one, or the first point of the loop section at the end.
 *
 * The track blob is a loader-owned byte run (plans/native-loaders.md) that keeps its own position words: reads of it go through the
 * track_blob_* readers (track_blob.h). The road tables are decoded from it once, here, into typed host tables (road_tables below): the branch
 * records (RoadBranch, with their point runs as RoadPoint pointers), the point array (the main road's map_net points, then each branch's run:
 * track_state_block.vertex_count RoadPoint records) and the four route lists (NlRoutePt8). road_graph.branches, route_pts, track_vertex_table and
 * routes[k].points name these tables; they are entered in the address map as pointer-only entries at the blob positions the original stored
 * (so each pointer word is the address the original had, and the blob's bytes stay its own) and leave it when the blob's heap block is freed or
 * the next track is decoded. The blob still gets the words the original wrote into it (each branch record's point-run address, the links that
 * road_graph_link_build found); the typed tables are what the game reads. A position in the blob is a u32 only inside this file, where the format
 * stores it. road_graph_link_build takes typed arguments (the road branches with their point lists and the route points). track_bounds_compute
 * gathers its own vertices and ranges from the state and stores the bounds in the state's members.
 *
 * ROM: 0x800BAAA0 (696 bytes)
 * ROM: 0x800B93A8 (920 bytes)  gate_path_lengths_compute
 * ROM: 0x800B9338 (112 bytes)  path_point_next
 */
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_heap.h"
#include "native/loaders/nl_gen.h"
#include "native/nat_idx.h"
#include "native/nat_track_b6.h"
#include "native/nat_track_u6.h"
#include "track_blob.h"
void pp_gate_cross_indices_update(s16 mode);
void road_graph_link_build(RoadView *road, const RoadPointV *route);   /* physics/road_graph_link_build.c */
void track_bounds_compute(void);                                       /* track/track_bounds_compute.c: gathers the vertices and the ranges itself */

#define ROAD_SECTION_OFFSET 812   /* the road section follows the checkpoint section of the track blob */
#define BRANCH_RECORD 16u          /* bytes of a branch record in the blob */
#define POINT_RECORD 6u            /* bytes of a road point (three s16) */
#define ROUTE_RECORD 8u            /* bytes of a route point (three s16, the speed byte, the type byte) */
#define ROUTES 4
#define ROUTE_POINTS_MAX 2048u     /* route points a list can hold (the longest list of the route resources has 1400) */
#define BRANCHES_MAX ((u32)(sizeof road_tables.branches.b / sizeof road_tables.branches.b[0]))
#define POINTS_MAX ((u32)(sizeof road_tables.points.pts / sizeof road_tables.points.pts[0]))

/* the road tables of the loaded track, decoded from the blob */
static struct {
    RoadBranchTable branches;                    /* road_graph.branch_count records */
    RoutePtsBlock points;                        /* vertex_count points: the main road (map_net), then the run of each branch in order */
    NlRoutePt8 route[ROUTES][ROUTE_POINTS_MAX];  /* the four route lists (route_count(k) points each) */
    u32 base;                                    /* the blob position of the branch records (0: the tables are not in the address map) */
    u32 end;                                     /* the blob position after the last route list */
} road_tables;

/* a branch record of the blob keeps the position of its point run */
static void section_points_set(u32 section, u32 points)
{
    track_blob_set_word(section + 12, points);
}

/* the tables leave the address map */
static void road_tables_unmap(void)
{
    s32 k;

    if (road_tables.base == 0)
        return;
    nat_foreign_remove(road_tables.branches.b);
    nat_foreign_remove(road_tables.points.pts);
    for (k = 0; k < ROUTES; k++)
        nat_foreign_remove(road_tables.route[k]);
    road_tables.base = 0;
}

/* the heap block [addr, addr + size) is freed: when it held the blob the tables were decoded from, their address-map entries go */
static void road_tables_forget(u32 addr, u32 size)
{
    if (road_tables.base != 0 && road_tables.base >= addr && road_tables.end <= addr + size)
        road_tables_unmap();
}

/* decodes the road section of the blob (the branch records at `branches_at`, the point array at `points_at`, the four route lists after the
 * branch runs) into road_tables, enters the tables in the address map at those positions and points the state's pointers at them. The blob gets
 * each branch record's point-run position, as the original stored it. */
static void road_tables_decode(u32 branches_at, u32 points_at)
{
    static int hook_added;
    u32 count = road_graph.branch_count;
    u32 vertices = track_state_block.vertex_count;
    u32 run = points_at + (u32)map_net * POINT_RECORD;
    u32 first = (u32)map_net;
    u32 i;
    s32 k;

    if (!hook_added) {
        nat_heap_free_hook_add(road_tables_forget);
        hook_added = 1;
    }
    road_tables_unmap();
    if (count > BRANCHES_MAX)
        pp_fault("road_data_load: more branch records than the table holds", count);
    if (vertices > POINTS_MAX)
        pp_fault("road_data_load: more road points than the table holds", vertices);
    memset(&road_tables, 0, sizeof road_tables);
    for (i = 0; i < vertices; i++) {
        RoadPoint *point = &road_tables.points.pts[i];

        point->x = track_blob_s16(points_at + POINT_RECORD * i);
        point->y = track_blob_s16(points_at + POINT_RECORD * i + 2u);
        point->z = track_blob_s16(points_at + POINT_RECORD * i + 4u);
    }
    for (i = 0; i < count; i++) {
        u32 record = branches_at + BRANCH_RECORD * i;
        RoadBranch *branch = &road_tables.branches.b[i];

        branch->type = track_blob_u8(record);
        branch->next = (s8)track_blob_u8(record + 1u);
        branch->next_pos = track_blob_u16(record + 2u);
        branch->prev = (s8)track_blob_u8(record + 4u);
        branch->prev_pos = track_blob_u16(record + 6u);
        branch->section = (s8)track_blob_u8(record + 8u);
        branch->num = track_blob_u16(record + 10u);
        if (first + branch->num > POINTS_MAX)
            pp_fault("road_data_load: a branch run past the point table", i);
        branch->pts = &road_tables.points.pts[first];
        section_points_set(record, run);
        run += (u32)branch->num * POINT_RECORD;
        first += branch->num;
    }
    for (k = 0; k < ROUTES; k++) {
        u32 points;

        routes[k].numPoints = track_blob_u32(run);   /* the record's other word is replaced by the points pointer below */
        points = routes[k].numPoints >> 16;
        if (points > ROUTE_POINTS_MAX)
            pp_fault("road_data_load: a route list longer than the table holds", (u32)k);
        route_point_counts[k] = (s16)points;
        route_data_pos[k] = run + 8;
        for (i = 0; i < points; i++) {
            u32 at = run + 8u + ROUTE_RECORD * i;
            NlRoutePt8 *point = &road_tables.route[k][i];

            point->x = track_blob_s16(at);
            point->y = track_blob_s16(at + 2u);
            point->z = track_blob_s16(at + 4u);
            point->speed = track_blob_u8(at + 6u);
            point->type = track_blob_u8(at + 7u);
        }
        nat_foreign_add(run + 8u, points * ROUTE_RECORD, road_tables.route[k], points * (u32)sizeof(NlRoutePt8), ROUTE_RECORD,
                        (u32)sizeof(NlRoutePt8), "map");
        routes[k].points = road_tables.route[k];
        run = run + 8u + points * ROUTE_RECORD;
    }
    nat_foreign_add(points_at, vertices * POINT_RECORD, road_tables.points.pts, vertices * (u32)sizeof(RoadPoint), POINT_RECORD,
                    (u32)sizeof(RoadPoint), "map");
    if (count > 0)
        nat_foreign_add(branches_at, count * BRANCH_RECORD, road_tables.branches.b, count * (u32)sizeof(RoadBranch), BRANCH_RECORD,
                        (u32)sizeof(RoadBranch), "map");
    road_tables.base = branches_at;
    road_tables.end = run;
    track_vertex_table = &road_tables.points.pts[0].x;
    route_pts = &road_tables.points;
    road_graph.branches = count > 0 ? &road_tables.branches : NULL;
}

/* ---- typed views of the road tables, for road_graph_link_build */

/* the road branches of road_graph with their point runs (RoadPointV copies of the RoadPoint runs), as the road view of road_graph_link_build;
 * road_view_free releases it */
static void road_view_read(RoadView *view)
{
    s32 i, k;

    view->count = road_graph.branch_count;
    view->branch = (RoadBranchV *)calloc((size_t)(view->count > 0 ? view->count : 1), sizeof(RoadBranchV));
    for (i = 0; i < view->count; i++) {
        const RoadBranch *from = &road_graph.branches->b[nat_idx(i, BRANCHES_MAX)];
        RoadBranchV *branch = &view->branch[i];
        RoadPointV *points = (RoadPointV *)calloc((size_t)(from->num > 0 ? from->num : 1), sizeof *points);

        branch->type = from->type;
        branch->next = from->next;
        branch->next_pos = from->next_pos;
        branch->prev = from->prev;
        branch->prev_pos = from->prev_pos;
        branch->section = from->section;
        branch->num_points = from->num;
        for (k = 0; k < from->num; k++) {
            points[k].x = from->pts[k].x;
            points[k].y = from->pts[k].y;
            points[k].z = from->pts[k].z;
        }
        branch->points = points;
    }
}

static void road_view_free(RoadView *view)
{
    s32 i;

    for (i = 0; i < view->count; i++)
        free((void *)view->branch[i].points);
    free(view->branch);
}

/* the links and the section that road_graph_link_build found, back into the branch records: the typed table, and the blob's records as the
 * original wrote them (at the address the branches pointer names) */
static void road_links_store(const RoadView *view)
{
    u32 at = view->count > 0 ? nat_map_n64(road_graph.branches) : 0;
    s32 i;

    for (i = 0; i < view->count; i++) {
        const RoadBranchV *branch = &view->branch[i];
        RoadBranch *to = &road_graph.branches->b[nat_idx(i, BRANCHES_MAX)];
        u32 record = at + BRANCH_RECORD * (u32)i;

        to->next = branch->next;
        to->next_pos = branch->next_pos;
        to->prev = branch->prev;
        to->prev_pos = branch->prev_pos;
        to->section = branch->section;
        track_blob_put_u8(record + 1u, (u8)branch->next);
        track_blob_put_s16(record + 2u, (s16)branch->next_pos);
        track_blob_put_u8(record + 4u, (u8)branch->prev);
        track_blob_put_s16(record + 6u, (s16)branch->prev_pos);
        track_blob_put_u8(record + 8u, (u8)branch->section);
    }
}

/* links the road graph of the state: the branches of road_graph with their point runs, the route points of route_pts (map_net of them) */
static void road_links_build(void)
{
    RoadPointV *route = (RoadPointV *)calloc((size_t)(map_net > 0 ? map_net : 1), sizeof *route);
    RoadView road;
    s32 i;

    for (i = 0; i < map_net; i++) {
        const RoadPoint *point = &route_pts->pts[nat_idx(i, POINTS_MAX)];

        route[i].x = point->x;
        route[i].y = point->y;
        route[i].z = point->z;
    }
    road_view_read(&road);
    road_graph_link_build(&road, route);
    road_links_store(&road);
    road_view_free(&road);
    free(route);
}

/* the track bounds of the loaded vertices: the callee gathers its vertices and ranges from the state and stores the bounds there */
static void track_bounds_update(void)
{
    track_bounds_compute();
}

/* the point after `point` on route 0: the next one, or at the end of the route the first point of the loop section */
static s16 point_next(s16 point)
{
    if (point + 1 == route_count(0))
        return cp_first_point(&checkpoints[nat_idx(cp_hdr.loop_checkpoint, 10)], 0);
    return (s16)(point + 1);
}

/* the length of the segment from point p to q of route 0 (route points are s16 x, y, z and a weight byte, the speed); the weight comes back in
 * *weight */
static f32 segment_length(const NlRoutePt8 *points, s32 p, s32 q, f32 *weight)
{
    const NlRoutePt8 *from = &points[nat_idx(p, ROUTE_POINTS_MAX)];
    const NlRoutePt8 *to = &points[nat_idx(q, ROUTE_POINTS_MAX)];
    f32 dx = (f32)(to->x - from->x);
    f32 dy = (f32)(to->y - from->y);
    f32 dz = (f32)(to->z - from->z);

    *weight = (f32)from->speed;
    return sqrtf(dz * dz + (dx * dx + dy * dy));
}

static void gate_path_lengths_compute(void)
{
    f32 k = route_speed_scale;
    s32 pass;
    s32 section;
    s32 sum_section;
    f32 total;

    for (pass = 0; pass < 2; pass++) {
        /* how often the walk reaches the finish section before it ends: a pass with the arming section 0, or the second pass, goes round the
         * loop once; the first one twice */
        s32 visits_left = cp_hdr.arming_checkpoint == 0 || pass != 0 ? 1 : 2;

        section = pass == 0 ? cp_hdr.arming_checkpoint : cp_hdr.finish_checkpoint;
        do {
            s32 next = section + 1;
            Checkpoint *cp;
            s32 end_point, p;
            const NlRoutePt8 *points;
            f32 length = 0.0f, w;

            if (next == cp_hdr.count)
                next = cp_hdr.loop_checkpoint;
            if (next < section)
                end_point = route_count(0);
            else
                end_point = (u16)NAT_AT(checkpoints, next).first_point;
            end_point -= 1;
            cp = &NAT_AT(checkpoints, section);
            p = cp->first_point;
            points = routes[0].points;
            while (p < end_point) {
                length = length + segment_length(points, p, p + 1, &w) / (w * k);
                p++;
            }
            {
                f32 tail = segment_length(points, p, point_next((s16)p), &w);

                if (pass == 0)
                    cp->timer_a = (s16)pp_f2i_s32(length + tail / (w * k));
                else
                    cp->timer_b = (s16)pp_f2i_s32(length + tail / (w * k));
            }
            section = next;
            if (section == cp_hdr.finish_checkpoint)
                visits_left--;
        } while (visits_left > 0);
    }
    section = cp_hdr.finish_checkpoint;
    cp_hdr.start_time = (s16)(checkpoints[0].timer_a + 10);
    total = 0.0f;
    sum_section = section;
    do {
        s32 next = sum_section + 1;

        total = total + (f32)NAT_AT(checkpoints, sum_section).timer_b;
        if (sum_section == cp_hdr.count - 1)
            next = cp_hdr.loop_checkpoint;
        sum_section = next;
    } while (sum_section != section);
    {
        f32 share = total / 3.0e1f;

        cp_hdr.start_time = (s16)pp_f2i_s32((f32)cp_hdr.start_time + share);
        NAT_AT(checkpoints, section).timer_b = (s16)pp_f2i_s32((f32)NAT_AT(checkpoints, section).timer_b + share);
    }
}

void pp_road_data_load(void)
{
    u32 blob;
    u32 sections;
    s32 i;

    if (no_hud != 0) {
        gate_path_lengths_compute();
        pp_gate_cross_indices_update(-1);
        road_links_build();
        track_bounds_update();
        gate_path_lengths_compute();
        return;
    }
    blob = track_blob + ROAD_SECTION_OFFSET;
    /* the header: the node count, a halfword and the three bytes after the branch count that the model keeps (road_header_extra), the branch
     * count; its two pointer words are not read (the branches pointer is set by the decode) */
    map_net = track_blob_u16(blob);
    road_header_extra.halfword_after_node_count = track_blob_u16(blob + 2);
    road_graph.branch_count = track_blob_u8(blob + 8);
    for (i = 0; i < 3; i++)
        road_header_extra.bytes_after_branch_count[i] = track_blob_u8(blob + 9 + (u32)i);
    road_branch_table_pos = road_graph.branch_count > 0 ? blob + 16 : 0;
    sections = blob + 16 + (u32)road_graph.branch_count * BRANCH_RECORD;
    track_state_block.vertex_count = track_blob_u16(sections);
    road_tables_decode(blob + 16, sections + 2);
    pp_gate_cross_indices_update(-1);
    road_links_build();
    track_bounds_update();
    gate_path_lengths_compute();
}
