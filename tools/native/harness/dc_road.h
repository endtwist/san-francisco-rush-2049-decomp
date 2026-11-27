/*
 * dc_road.h -- the road tables of the loaded track, for the entries of the harness.
 *
 * In the game road_data_load decodes the road section of the track blob into typed tables (the branch records with their point runs, the point
 * table, the four route lists) and points road_graph.branches, route_pts, track_vertex_table and routes[k].points at them, entered in the address
 * map as pointer-only entries at the blob positions (game/audio/road_data_load.c). The state a case imports has only the words of the image there.
 * dc_road_tables_load does what the loader does, from the image: it reads the records at the addresses the pointer words hold (the tables'
 * capacity of them: a case carries the words the original read, and the original reads a record by its index without reading the count),
 * registers the tables at those addresses and points the state's pointers at them. A branch's point run is the place in the point table its point word names (none when the word names no place in it). The bytes stay the image's (pointer-only
 * entries): an entry that changes the records writes them back itself. The tables of a previous load leave the address map first.
 *
 * Used by the hand entries of the road functions and, through `dc-pre: dc_road_tables_load();` (tools/native/dc_headers.tsv), by the generated
 * entries of the functions that read the tables.
 */
#ifndef DC_ROAD_H
#define DC_ROAD_H
#include "native/types.h"
#include "native/nat.h"
#include "../tools/native/harness/nat_ser.h"
#include "nat_thunk_b6.h"
#include "native/loaders/nl_gen.h"

#include "native/nat_track_b6.h"
#define DC_ROAD_BRANCHES ROAD_TABLE_BRANCHES
#define DC_ROAD_POINTS ROAD_TABLE_POINTS
#define DC_ROUTE_POINTS ROUTE_LIST_POINTS

static struct {
    RoadBranchTable branches;
    RoutePtsBlock points;
    NlRoutePt8 route[4][1 + DC_ROUTE_POINTS];   /* [0] the list's header record (the 8 bytes before its points), then the points */
    RoadBranchTable *branches_was;     /* the state's pointers before the load */
    RoutePtsBlock *points_was;
    s16 *vertices_was;
    NlRoutePt8 *route_was[4];
    int loaded;
} dc_road;

/* the tables leave the address map; with `restore` the state's pointers get back the values the load found (an entry that writes the records
 * back through their addresses after the call does this first) */
static inline void dc_road_tables_unload(int restore)
{
    s32 k;

    if (!dc_road.loaded)
        return;
    if (restore) {
        road_graph.branches = dc_road.branches_was;
        route_pts = dc_road.points_was;
        track_vertex_table = dc_road.vertices_was;
        for (k = 0; k < 4; k++)
            routes[k].points = dc_road.route_was[k];
    }
    nat_foreign_remove(dc_road.branches.b);
    nat_foreign_remove(dc_road.points.pts);
    for (k = 0; k < 4; k++)
        nat_foreign_remove(&dc_road.route[k][1]);
    dc_road.loaded = 0;
}

/* record i of `size` bytes at `at` lies in RDRAM (a table near the end of the heap has fewer records before the end than its capacity) */
static inline int dc_road_in_rdram(u32 at, u32 i, u32 size)
{
    return (at & 0x1FFFFFFFu) + size * (i + 1u) <= 0x800000u;
}

/* The place of the point table when no pointer word of the case names it (the original read a branch's run through the branch's word only): the
 * runs lie in the table one after another, so the first of the runs the case holds is a place in it (a word the case does not hold reads 0). */
static inline u32 dc_road_first_run(u32 branches_at)
{
    u32 first = 0, i;

    for (i = 0; i < DC_ROAD_BRANCHES && dc_road_in_rdram(branches_at, i, 16u); i++) {
        u32 run = nt_word(branches_at + 16u * i + 12u);

        if (run >= 0x80000000u && run < 0x80800000u && (first == 0 || run < first))
            first = run;
    }
    return first;
}

static inline void dc_road_tables_load(void)
{
    u32 vertices = track_state_block.vertex_count;
    u32 count = road_graph.branch_count;
    u32 points_word = nt_word(nat_map_n64(&route_pts));
    u32 vertex_word = nt_word(nat_map_n64(&track_vertex_table));
    u32 points_at = points_word != 0 ? points_word : vertex_word;   /* the point table: route_pts names it, track_vertex_table the same table */
    u32 branches_at = nt_word(nat_map_n64(&road_graph.branches));
    u32 i;
    s32 k;

    if (points_at == 0 && branches_at != 0)
        points_at = dc_road_first_run(branches_at);

    dc_road_tables_unload(0);       /* a load of an earlier case: the state's pointers are this case's */
    memset(&dc_road, 0, sizeof dc_road);
    dc_road.branches_was = road_graph.branches;
    dc_road.points_was = route_pts;
    dc_road.vertices_was = track_vertex_table;
    for (k = 0; k < 4; k++)
        dc_road.route_was[k] = routes[k].points;
    if (vertices > DC_ROAD_POINTS || count > DC_ROAD_BRANCHES)
        pp_fault("dc_road_tables_load: the road section is larger than the tables", vertices);
    if (points_at != 0) {
        for (i = 0; i < DC_ROAD_POINTS && dc_road_in_rdram(points_at, i, 6u); i++) {
            dc_road.points.pts[i].x = nt_get_s16(points_at + 6u * i);
            dc_road.points.pts[i].y = nt_get_s16(points_at + 6u * i + 2u);
            dc_road.points.pts[i].z = nt_get_s16(points_at + 6u * i + 4u);
        }
        if (points_word == points_at || vertex_word == points_at)
            nat_foreign_add(points_at, (vertices ? vertices : 1u) * 6u, dc_road.points.pts, (vertices ? vertices : 1u) * (u32)sizeof(RoadPoint), 6u,
                            (u32)sizeof(RoadPoint), "map");
        if (points_word == points_at)
            route_pts = &dc_road.points;
        if (vertex_word == points_at)
            track_vertex_table = &dc_road.points.pts[0].x;
    }
    if (branches_at != 0) {
        for (i = 0; i < DC_ROAD_BRANCHES && dc_road_in_rdram(branches_at, i, 16u); i++) {
            u32 record = branches_at + 16u * i;
            u32 run = nt_word(record + 12u);
            RoadBranch *b = &dc_road.branches.b[i];

            b->type = nt_get_u8(record);
            b->next = (s8)nt_get_u8(record + 1u);
            b->next_pos = nt_get_u16(record + 2u);
            b->prev = (s8)nt_get_u8(record + 4u);
            b->prev_pos = nt_get_u16(record + 6u);
            b->section = (s8)nt_get_u8(record + 8u);
            b->num = nt_get_u16(record + 10u);
            if (points_at != 0 && run >= points_at && (run - points_at) % 6u == 0 && (run - points_at) / 6u < DC_ROAD_POINTS)
                b->pts = &dc_road.points.pts[(run - points_at) / 6u];   /* else no run: the word names no place in the table */
        }
        nat_foreign_add(branches_at, (count ? count : 1u) * 16u, dc_road.branches.b, (count ? count : 1u) * (u32)sizeof(RoadBranch), 16u,
                        (u32)sizeof(RoadBranch), "map");
        road_graph.branches = &dc_road.branches;
    }
    for (k = 0; k < 4; k++) {
        u32 at = nt_word(nat_map_n64(&routes[k].points));
        u32 n = routes[k].numPoints >> 16;

        if (at == 0)
            continue;
        if (dc_road_in_rdram(at - 8u, 0, 8u)) {        /* the list's header record, as the loader keeps it before the points (route_list_point of index -1) */
            NlRoutePt8 *h = &dc_road.route[k][0];

            h->x = nt_get_s16(at - 8u);
            h->y = nt_get_s16(at - 6u);
            h->z = nt_get_s16(at - 4u);
            h->speed = nt_get_u8(at - 2u);
            h->type = nt_get_u8(at - 1u);
        }
        for (i = 0; i < DC_ROUTE_POINTS && dc_road_in_rdram(at, i, 8u); i++) {
            NlRoutePt8 *p = &dc_road.route[k][1 + i];

            p->x = nt_get_s16(at + 8u * i);
            p->y = nt_get_s16(at + 8u * i + 2u);
            p->z = nt_get_s16(at + 8u * i + 4u);
            p->speed = nt_get_u8(at + 8u * i + 6u);
            p->type = nt_get_u8(at + 8u * i + 7u);
        }
        nat_foreign_add(at, (n ? n : 1u) * 8u, &dc_road.route[k][1], (n ? n : 1u) * (u32)sizeof(NlRoutePt8), 8u, (u32)sizeof(NlRoutePt8), "map");
        routes[k].points = &dc_road.route[k][1];
    }
    dc_road.loaded = 1;
}
#endif
