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
 * routes[k].points name these tables; they are the records over the blob's bytes at the positions the original stored (nat_heap_records_attach:
 * each pointer word is the address the original had) until the blob's heap block is freed or the next track is decoded. The blob still gets the words the original wrote into it (each branch record's point-run address, the links that
 * road_graph_link_build found); the typed tables are what the game reads. A position in the blob is a u32 only inside this file, where the format
 * stores it. road_graph_link_build links the branch records of the table in place (a RoadView of them, with the main road's points).
 * track_bounds_compute reads the tables itself and stores the bounds in the state's members.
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
#include "native/nat_track_b6.h"
#include "native/nat_track_u6.h"
#include "track_blob.h"
void gate_cross_indices_update(s16 mode);
void road_graph_link_build(RoadView *road, const RoadPoint *route);    /* physics/road_graph_link_build.c */
void track_bounds_compute(void);                                       /* track/track_bounds_compute.c: reads the road tables itself */

#define ROAD_SECTION_OFFSET 812   /* the road section follows the checkpoint section of the track blob */
#define BRANCH_RECORD 16u          /* bytes of a branch record in the blob */
#define POINT_RECORD 6u            /* bytes of a road point (three s16) */
#define ROUTE_RECORD 8u            /* bytes of a route point (three s16, the speed byte, the type byte) */
#define ROUTES 4
#define ROUTE_POINTS_MAX ROUTE_LIST_POINTS   /* route points a list can hold (nat_track_b6.h) */
#define ROUTE_STREAM_RECORDS (ROUTES * (1 + ROUTE_POINTS_MAX))   /* the four lists, each a header record and its points */
#define ROUTE_AFTER_RECORDS 16   /* the records past the last list a read reaches: a route index stays below route 0's count, and the route resources' route 3 is at
                                  * most 15 points shorter than their route 0 (TRACK5: 857 and 872) */
#define BRANCHES_MAX ((u32)(sizeof road_tables.branches.b / sizeof road_tables.branches.b[0]))
#define POINTS_MAX ((u32)(sizeof road_tables.points.pts / sizeof road_tables.points.pts[0]))

/* the road tables of the loaded track, decoded from the blob */
static struct {
    RoadBranchTable branches;                    /* road_graph.branch_count records */
    RoutePtsBlock points;                        /* vertex_count points: the main road (map_net), then the run of each branch in order */
    NlRoutePt8 stream[ROUTE_STREAM_RECORDS];     /* the four route lists as the blob holds them, one after the other: list k is its header record at
                                                  * stream[first[k]] (route_header_record) followed by its route_count(k) points */
    u32 first[ROUTES];                           /* the stream index of each list's header record */
    u32 records;                                 /* the records of the stream (the four headers and their points) */
    NlRoutePt8 after[ROUTE_AFTER_RECORDS];       /* the records past the last list as the last read of each found them (route_list_point) */
    u32 branches_at;                             /* the blob offset of the branch records */
    u32 base;                                    /* the original's address of the branch records (0: the tables stand for no blob) */
    u32 end;                                     /* the original's address after the last route list (the heap reads past it, route_list_point) */
} road_tables;

/* The header of a route list (8 bytes: the point count in the high half of the first word; the rest of the header is zero in every route resource) seen as a
 * route point record, as the original reads it when an index runs past the end of the list before it: x is the count, y the rest of the first word, z the
 * high half of the second word, speed and type its low bytes. */
static NlRoutePt8 route_header_record(u32 word0, u32 word1)
{
    NlRoutePt8 r;

    r.x = (s16)(word0 >> 16);
    r.y = (s16)word0;
    r.z = (s16)(word1 >> 16);
    r.speed = (u8)(word1 >> 8);
    r.type = (u8)word1;
    return r;
}

/* a branch record of the blob keeps the address of its point run */
static void section_points_set(u32 section, u32 points)
{
    track_blob_set_word(section + 12, track_blob_origin(points));
}

/* the tables stop standing for the blob's records */
static void road_tables_unmap(void)
{
    s32 k;

    if (road_tables.base == 0)
        return;
    nat_heap_records_detach(road_tables.branches.b);
    nat_heap_records_detach(road_tables.points.pts);
    for (k = 0; k < ROUTES; k++)
        nat_heap_records_detach(&road_tables.stream[road_tables.first[k] + 1]);
    road_tables.base = 0;
}

/* the heap payload [payload, payload + size) is released: when it held the blob the tables were decoded from, they stop standing for its records */
static void road_tables_forget(void *payload, u32 size)
{
    u32 addr = heap_payload_origin(payload);

    if (road_tables.base != 0 && road_tables.base >= addr && road_tables.end <= addr + size)
        road_tables_unmap();
}

/* decodes the road section of the blob (the branch records at `branches_at`, the point array at `points_at`, the four route lists after the
 * branch runs) into road_tables, makes the tables the records over those positions and points the state's pointers at them. The blob gets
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
    road_tables.records = 0;
    for (k = 0; k < ROUTES; k++) {
        u32 points;
        u32 head = road_tables.records;   /* the stream index of the list's header record */

        routes[k].numPoints = track_blob_u32(run);   /* the record's other word is replaced by the points pointer below */
        points = routes[k].numPoints >> 16;
        if (points > ROUTE_POINTS_MAX)
            pp_fault("road_data_load: a route list longer than the table holds", (u32)k);
        route_point_counts[k] = (s16)points;
        route_data_pos[k] = track_blob_origin(run + 8);
        road_tables.first[k] = head;
        road_tables.stream[head] = route_header_record(routes[k].numPoints, track_blob_u32(run + 4u));
        road_tables.records = head + 1u + points;
        for (i = 0; i < points; i++) {
            u32 at = run + 8u + ROUTE_RECORD * i;
            NlRoutePt8 *point = &road_tables.stream[head + 1u + i];

            point->x = track_blob_s16(at);
            point->y = track_blob_s16(at + 2u);
            point->z = track_blob_s16(at + 4u);
            point->speed = track_blob_u8(at + 6u);
            point->type = track_blob_u8(at + 7u);
        }
        if (points != 0)
            nat_heap_records_attach(NAT_SID_NlRoutePt8, track_blob + run + 8u, &road_tables.stream[head + 1u], points, ROUTE_RECORD);
        routes[k].points = &road_tables.stream[head + 1u];
        run = run + 8u + points * ROUTE_RECORD;
    }
    if (vertices > 0)
        nat_heap_records_attach(NAT_SID_RoadPoint, track_blob + points_at, road_tables.points.pts, vertices, POINT_RECORD);
    if (count > 0)
        nat_heap_records_attach(NAT_SID_RoadBranch, track_blob + branches_at, road_tables.branches.b, count, BRANCH_RECORD);
    road_tables.branches_at = branches_at;
    road_tables.base = track_blob_origin(branches_at);
    road_tables.end = track_blob_origin(run);
    track_vertex_table = &road_tables.points.pts[0].x;
    route_pts = &road_tables.points;
    road_graph.branches = count > 0 ? &road_tables.branches : NULL;
}

/* Point i of route list `set` as the original reads it (the list's points from routes[set].points on, 8 bytes each, with no bound). An index below the
 * list's count is one of its points; an index past it runs on into the lists after it as the blob lays them out: the next list's header record, then its
 * points (road_tables.stream holds the four lists so, one after the other). Past the last list the blob ends and the bytes are the game heap's: the
 * unused tail of the blob's heap block, then the header of the next block and the start of its payload (nat_heap_bytes), read as the memory holds them at
 * the time of the read. An index reaches past its list where a function advances it on another route's count (init_camera_on_track walks route 0's
 * points but reads the car's route); it stays below route 0's count, so it reaches at most ROUTE_AFTER_RECORDS records past the last list. */
/* the route point record at the original's address `at` (the heap's bytes there), decoded into r */
static const NlRoutePt8 *route_record_at(u32 at, NlRoutePt8 *r)
{
    u8 bytes[ROUTE_RECORD];

    nat_heap_bytes(at, bytes, ROUTE_RECORD);
    r->x = (s16)((bytes[0] << 8) | bytes[1]);
    r->y = (s16)((bytes[2] << 8) | bytes[3]);
    r->z = (s16)((bytes[4] << 8) | bytes[5]);
    r->speed = bytes[6];
    r->type = bytes[7];
    return r;
}

const NlRoutePt8 *route_list_point(s32 set, s32 i)
{
    static NlRoutePt8 before[4];       /* records before the stream: the blob's bytes before its first list, then the heap's (read at each call) */
    static u32 before_next;
    const NlRoutePt8 *p;

    /* an index below the list's first point (a route that does not cross a gate has -1 as that gate's first point, and the point index takes it):
     * the records before the list in the stream, as the original reads the bytes before its points: the list's header record, then the list before it;
     * before the first list, the bytes the original's address names there (the stream's records end at road_tables.end) */
    if (i < 0) {
        const NlRoutePt8 *first = NAT_AT(routes, set).points;
        int in_stream = first >= road_tables.stream && first < &road_tables.stream[road_tables.records];

        if (in_stream && (s32)(first - road_tables.stream) + i < 0) {
            u32 back = road_tables.records - (u32)((s32)(first - road_tables.stream) + i);   /* records from this one to the stream's end */
            return route_record_at(road_tables.end - ROUTE_RECORD * back, &before[before_next++ % 4]);
        }
        if (!in_stream && i != -1)    /* a list held elsewhere carries its own header record before it, nothing more */
            pp_fault("route_list_point: an index before a route list held outside the stream", (u32)i);
        return first + i;
    }
    p = &NAT_AT_RUN(NAT_AT(routes, set).points, ROUTE_POINTS_MAX, i);
    const NlRoutePt8 *end = &road_tables.stream[road_tables.records];
    u32 j;

    /* like the original this reads no count: the point is the record i places after the list's first, in the stream the lists were decoded to */
    if (!(p >= end && NAT_AT(routes, set).points >= road_tables.stream && NAT_AT(routes, set).points < end))
        return p;
    j = (s32)(p - end);
    return route_record_at(road_tables.end + ROUTE_RECORD * j, &NAT_AT(road_tables.after, j));
}

/* the links and the section that road_graph_link_build found, into the blob's branch records as the original wrote them (at the address the
 * branches pointer names) */
static void road_links_store(const RoadView *view)
{
    u32 at = road_tables.branches_at;   /* the records road_graph.branches was decoded from */
    s32 i;

    for (i = 0; i < view->count; i++) {
        const RoadBranch *branch = &view->branch[i];
        u32 record = at + BRANCH_RECORD * (u32)i;

        track_blob_put_u8(record + 1u, (u8)branch->next);
        track_blob_put_s16(record + 2u, (s16)branch->next_pos);
        track_blob_put_u8(record + 4u, (u8)branch->prev);
        track_blob_put_s16(record + 6u, (s16)branch->prev_pos);
        track_blob_put_u8(record + 8u, (u8)branch->section);
    }
}

/* links the road graph of the state in place: the branch records of road_graph, the main road's points (the first map_net of route_pts) */
static void road_links_build(void)
{
    RoadView road = road_view();

    road_graph_link_build(&road, route_pts->pts);
    road_links_store(&road);
}

/* the track bounds of the loaded vertices: the callee reads the point table and the branch runs and stores the bounds in the state */
static void track_bounds_update(void)
{
    track_bounds_compute();
}

/* the point after `point` on route 0: the next one, or at the end of the route the first point of the loop section */
static s16 point_next(s16 point)
{
    if (point + 1 == route_count(0))
        return cp_first_point(&NAT_AT(checkpoints, cp_hdr.loop_checkpoint), 0);
    return (s16)(point + 1);
}

/* the length of the segment from point p to q of route 0 (route points are s16 x, y, z and a weight byte, the speed); the weight comes back in
 * *weight */
static f32 segment_length(const NlRoutePt8 *points, s32 p, s32 q, f32 *weight)
{
    const NlRoutePt8 *from = &NAT_AT_RUN(points, ROUTE_POINTS_MAX, p);
    const NlRoutePt8 *to = &NAT_AT_RUN(points, ROUTE_POINTS_MAX, q);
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

void road_data_load(void)
{
    u32 blob;
    u32 sections;
    s32 i;

    if (no_hud != 0) {
        gate_path_lengths_compute();
        gate_cross_indices_update(-1);
        road_links_build();
        track_bounds_update();
        gate_path_lengths_compute();
        return;
    }
    blob = ROAD_SECTION_OFFSET;
    /* the header: the node count, a halfword and the three bytes after the branch count that the model keeps (road_header_extra), the branch
     * count; its two pointer words are not read (the branches pointer is set by the decode) */
    map_net = track_blob_u16(blob);
    road_header_extra.halfword_after_node_count = track_blob_u16(blob + 2);
    road_graph.branch_count = track_blob_u8(blob + 8);
    for (i = 0; i < 3; i++)
        road_header_extra.bytes_after_branch_count[i] = track_blob_u8(blob + 9 + (u32)i);
    road_branch_table_pos = road_graph.branch_count > 0 ? track_blob_origin(blob + 16) : 0;
    sections = blob + 16 + (u32)road_graph.branch_count * BRANCH_RECORD;
    track_state_block.vertex_count = track_blob_u16(sections);
    road_tables_decode(blob + 16, sections + 2);
    gate_cross_indices_update(-1);
    road_links_build();
    track_bounds_update();
    gate_path_lengths_compute();
}
