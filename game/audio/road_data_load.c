/*
 * road_data_load — parses the road-graph data of a loaded track.
 *
 * With no_hud clear it reads the track blob at track_blob + 812: a 16-byte header (map_net, the branch count and the bytes after it), the section records (position
 * saved in road_branch_table_pos), a u16 count (the vertex count) followed by the 6-byte point array (track_vertex_table, also route_pts), the
 * per-section point runs (the blob's own section records get the position of their point run at +12), and four lists with an 8-byte header
 * each (copied to routes[], counts to route_point_counts, data positions to route_data_pos). Either way it ends by calling pp_gate_cross_indices_update(-1),
 * road_graph_link_build, track_bounds_compute and gate_path_lengths_compute.
 *
 * gate_path_lengths_compute (static) walks the checkpoint sections in loop order and sums segment lengths along the route-0 point list (sqrt of the
 * squared s16 deltas divided by a per-segment weight byte times the constant route_speed_scale), storing the sums as s16 in timer_a and timer_b of each
 * section; it then sets the header's first field to the first section's timer_a plus 10 and adds a share (the timer_b values summed, divided by
 * 30) to it and to the finish section's timer_b. point_next returns the point after one, or the first point of the loop section at the end.
 *
 * ROM: 0x800BAAA0 (696 bytes)
 * ROM: 0x800B93A8 (920 bytes)  gate_path_lengths_compute
 * ROM: 0x800B9338 (112 bytes)  path_point_next
 * Native: the track blob is a loader-owned byte run (plans/native-loaders.md) that keeps its own address words: reads of it go through the
 * track_blob_* readers (track_blob.h), the one write per section record through section_points_set. A position in the blob is a u32 only
 * inside this file, where the format stores it; every pointer member of the state gets a typed pointer (a token for a position inside the blob).
 * road_graph_link_build and track_bounds_compute are called directly: road_links_build and track_bounds_update read their typed arguments (the road
 * descriptors with their point lists, the route points, the vertex array and its ranges) from the blob through the track_blob_* readers and store the
 * links, sections and bounds the functions return into the blob's descriptor records and the state's members.
 */
#include <math.h>
#include <stdlib.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_track_b6.h"
#include "native/nat_track_u6.h"
#include "track_blob.h"
void pp_gate_cross_indices_update(s16 mode);
void road_graph_link_build(RoadView *road, const RoadPointV *route);   /* physics/road_graph_link_build.c */
void track_bounds_compute(const RoadPointV *vertices, s32 vertex_count, const VertexRangeV *ranges, s32 range_count, s16 bounds_min[3],
                          s16 bounds_max[3]);                          /* track/track_bounds_compute.c */

void pp_road_data_load(void);

/* a section record of the blob keeps the position of its point run at +12 */
static void section_points_set(u32 section, u32 points)
{
    track_blob_set_word(section + 12, points);
}

/* ---- typed views of the loaded road data, for the two typed callees */

/* `count` points (three s16 each, six bytes apart) at blob position `at`, as a malloc'd array (the caller frees it) */
static RoadPointV *points_read(u32 at, s32 count)
{
    RoadPointV *points = (RoadPointV *)calloc((size_t)(count > 0 ? count : 1), sizeof *points);
    s32 i;

    for (i = 0; i < count; i++) {
        points[i].x = track_blob_s16(at + 6u * (u32)i);
        points[i].y = track_blob_s16(at + 6u * (u32)i + 2u);
        points[i].z = track_blob_s16(at + 6u * (u32)i + 4u);
    }
    return points;
}

/* the 16-byte road descriptors at blob position `at` (type +0, next +1, next position +2, previous +4, previous position +6, section +8, point count +10,
 * the position of the point run +12) and every point run, as the road view of road_graph_link_build; road_view_free releases it */
static void road_view_read(RoadView *view, u32 at, s32 count)
{
    s32 i;

    view->count = count;
    view->branch = (RoadBranchV *)calloc((size_t)(count > 0 ? count : 1), sizeof(RoadBranchV));
    for (i = 0; i < count; i++) {
        u32 record = at + 16u * (u32)i;
        RoadBranchV *branch = &view->branch[i];

        branch->type = track_blob_u8(record);
        branch->next = (s8)track_blob_u8(record + 1u);
        branch->next_pos = track_blob_u16(record + 2u);
        branch->prev = (s8)track_blob_u8(record + 4u);
        branch->prev_pos = track_blob_u16(record + 6u);
        branch->section = (s8)track_blob_u8(record + 8u);
        branch->num_points = track_blob_u16(record + 10u);
        branch->points = points_read(track_blob_u32(record + 12u), branch->num_points);
    }
}

static void road_view_free(RoadView *view)
{
    s32 i;

    for (i = 0; i < view->count; i++)
        free((void *)view->branch[i].points);
    free(view->branch);
}

/* the links and the section that road_graph_link_build found, back into the descriptor records */
static void road_links_store(u32 at, const RoadView *view)
{
    s32 i;

    for (i = 0; i < view->count; i++) {
        const RoadBranchV *branch = &view->branch[i];
        u32 record = at + 16u * (u32)i;

        track_blob_put_u8(record + 1u, (u8)branch->next);
        track_blob_put_s16(record + 2u, (s16)branch->next_pos);
        track_blob_put_u8(record + 4u, (u8)branch->prev);
        track_blob_put_s16(record + 6u, (s16)branch->prev_pos);
        track_blob_put_u8(record + 8u, (u8)branch->section);
    }
}

/* links the road graph of the state: the descriptors of road_graph with their point runs, the route points of route_pts (map_net of them) */
static void road_links_build(void)
{
    RoadPointV *route = points_read(route_pts != NULL ? nat_map_n64(route_pts) : 0, map_net);
    u32 branches = nat_map_n64(road_graph.branches);
    RoadView road;

    road_view_read(&road, branches, road_graph.branch_count);
    road_graph_link_build(&road, route);
    road_links_store(branches, &road);
    road_view_free(&road);
    free(route);
}

/* ceil(a / b) for b > 0 */
static s64 ceil_div(s64 a, s64 b)
{
    s64 q = a / b;

    return (a % b != 0 && a > 0) ? q + 1 : q;
}

/* the bounds of the track vertices (track_vertex_table, vertex_count of them): the eligible ones are the first map_net and those of the descriptors of kind
 * 1, whose point run is a range of the vertex array */
static void track_bounds_update(void)
{
    s32 vertex_count = (s32)track_state_block.vertex_count;
    u32 vertex_base = nat_map_n64(track_vertex_table);
    RoadPointV *vertices = points_read(vertex_base, vertex_count);
    s32 range_count = (s32)road_graph.branch_count;
    u32 branches = nat_map_n64(road_graph.branches);
    VertexRangeV *ranges = (VertexRangeV *)calloc((size_t)(range_count > 0 ? range_count : 1), sizeof *ranges);
    s16 bounds_min[3];
    s16 bounds_max[3];
    s32 i;

    for (i = 0; i < range_count; i++) {
        u32 record = branches + 16u * (u32)i;
        s64 run = track_blob_u32(record + 12u);
        s64 length = track_blob_u16(record + 10u);

        ranges[i].kind = track_blob_u8(record);
        ranges[i].first = (s32)ceil_div(run - (s64)vertex_base, 6);
        ranges[i].count = (s32)(ceil_div(run + 6 * length - (s64)vertex_base, 6) - ranges[i].first);
    }
    track_bounds_compute(vertices, vertex_count, ranges, range_count, bounds_min, bounds_max);
    map_min = bounds_min[0];
    track_bounds.min_y = bounds_min[1];
    map_min_z = bounds_min[2];
    map_max = bounds_max[0];
    track_bounds.max_y = bounds_max[1];
    map_z_bounds.map_max_z = bounds_max[2];
    free(vertices);
    free(ranges);
}

/* the point after `point` on route 0: the next one, or at the end of the route the first point of the loop section */
static s16 point_next(s16 point)
{
    if (point + 1 == route_count(0))
        return cp_first_point(&checkpoints[nat_idx(cp_hdr.loop_checkpoint, 10)], 0);
    return (s16)(point + 1);
}

/* the segment from point p to q of route 0 (8-byte records: s16 x, y, z and a weight byte), as the delta vector and the weight byte */
static f32 segment_length(u32 points, s32 p, s32 q, f32 *weight)
{
    f32 dx = (f32)(track_blob_s16(points + (u32)q * 8u + 0) - track_blob_s16(points + (u32)p * 8u + 0));
    f32 dy = (f32)(track_blob_s16(points + (u32)q * 8u + 2) - track_blob_s16(points + (u32)p * 8u + 2));
    f32 dz = (f32)(track_blob_s16(points + (u32)q * 8u + 4) - track_blob_s16(points + (u32)p * 8u + 4));

    *weight = (f32)track_blob_u8(points + (u32)p * 8u + 6);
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
        /* a pass with the arming section 0, or the second pass, goes round the loop once; the first one twice */
        s32 wrapped = cp_hdr.arming_checkpoint == 0 || pass != 0;

        section = pass == 0 ? cp_hdr.arming_checkpoint : cp_hdr.finish_checkpoint;
        for (;;) {
            s32 next = section + 1;
            Checkpoint *cp;
            s32 end_point, p;
            u32 points;
            f32 length = 0.0f, w;

            if (next == cp_hdr.count)
                next = cp_hdr.loop_checkpoint;
            if (next < section)
                end_point = route_count(0);
            else
                end_point = (u16)NAT_AT(checkpoints, next).first_point_24_;
            end_point -= 1;
            cp = &NAT_AT(checkpoints, section);
            p = cp->first_point_24_;
            points = routes[0].points ? nat_map_n64(routes[0].points) : 0;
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
            if (next != cp_hdr.finish_checkpoint)
                continue;
            if (!wrapped) {
                wrapped = 1;
                continue;
            }
            break;
        }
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
    u32 points;
    u32 run;
    s32 i, k;

    if (no_hud != 0) {
        gate_path_lengths_compute();
        pp_gate_cross_indices_update(-1);
        road_links_build();
        track_bounds_update();
        gate_path_lengths_compute();
        return;
    }
    blob = track_blob + 812;
    /* the 16-byte header: the node count, a halfword and the three bytes after the branch count that the model keeps (road_header_extra), the branch
     * count; the two words at +4 and +12 are not read (the branches pointer is set below) */
    map_net = track_blob_u16(blob);
    road_header_extra.halfword_after_node_count = track_blob_u16(blob + 2);
    road_graph.branch_count = track_blob_u8(blob + 8);
    for (i = 0; i < 3; i++)
        road_header_extra.bytes_after_branch_count[i] = track_blob_u8(blob + 9 + (u32)i);
    road_branch_table_pos = blob + 16;
    sections = road_branch_table_pos + (u32)road_graph.branch_count * 16u;
    track_state_block.vertex_count = track_blob_u16(sections);
    points = sections + 2;
    track_vertex_table = (s16 *)nat_map_host(points);
    run = points + (u32)map_net * 6u;
    route_pts = (RoutePtsBlock *)track_vertex_table;
    if (road_graph.branch_count > 0) {
        road_graph.branches = (RoadBranchTable *)nat_map_host(road_branch_table_pos);
    } else {
        road_branch_table_pos = 0;
        road_graph.branches = NULL;
    }
    for (i = 0; i < road_graph.branch_count; i++) {
        u32 record = (road_branch_table_pos + (u32)i * 16u);

        section_points_set(record, run);
        run += (u32)track_blob_u16(record + 10) * 6u;
    }
    for (k = 0; k < 4; k++) {
        u32 count;

        routes[k].numPoints = track_blob_u32(run);   /* the record's other word (+4) is replaced by the points pointer below */
        count = routes[k].numPoints >> 16;
        route_point_counts[k] = (s16)count;
        route_data_pos[k] = run + 8;
        routes[k].points = (NlRoutePt8 *)nat_map_host(run + 8);
        run = run + 8 + count * 8u;
    }
    pp_gate_cross_indices_update(-1);
    road_links_build();
    track_bounds_update();
    gate_path_lengths_compute();
}
