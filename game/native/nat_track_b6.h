/*
 * nat_track_b6.h -- typed views of the track data that conversion batch B6 (round 1) reads, and the thunk gathers for them.
 *
 * The model has no typed members for the road descriptor array (road_graph.branches is a u32 word that holds the N64 address of a
 * loaded resource), for the route point lists or for the byte streams of the collision data: they are loader-owned arrays that the
 * native loaders hand out typed at the switch. A converted function takes them as typed pointers (RoadBranchV, RoadPointV, byte
 * streams); the registry thunk gathers them from the state (nt_get, explicit big-endian decode) for the recorded call.
 *
 * Checkpoint views: first_point[4] at N64 +0x24 and second_point[] at +0x2C are scalar members in the model (element 0 is named,
 * the others are raw_ members); cp_first_point / cp_second_point name the element and bound the index.
 */
#ifndef NAT_TRACK_B6_H
#define NAT_TRACK_B6_H
#include <stdlib.h>
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk_b6.h"

/* point of a road or route list: three s16 (6 bytes) */
typedef struct RoadPointV { s16 x, y, z; } RoadPointV;

/* one road descriptor (16 bytes in the resource) */
typedef struct RoadBranchV {
    u8 type;                   /* +0 */
    s8 next;                   /* +1 */
    u16 next_pos;              /* +2 */
    s8 prev;                   /* +4 */
    u16 prev_pos;              /* +6: also the end point index */
    s8 section;                /* +8: the route section the node belongs to (road_graph_link_build) */
    u16 num_points;            /* +10: also the length of the node */
    const RoadPointV *points;   /* +12 */
} RoadBranchV;

typedef struct RoadView {
    s32 count;
    RoadBranchV *branch;
} RoadView;

static inline s16 cp_first_point(const Checkpoint *c, s32 path)
{
    switch (path) {
    case 0: return c->first_point_24_;
    case 1: case 2: case 3: return c->first_point_alt[path - 1];
    }
    __builtin_trap();
}

static inline s16 cp_second_point(const Checkpoint *c, s32 path)
{
    if (path == 0)
        return c->second_point;
    if (path >= 1 && path <= 4)
        return c->second_point_rest[path - 1];
    __builtin_trap();
}

/* the point count of route set `set` (a u16 at the start of the 8-byte entry: the high half of the model's u32) */
static inline s32 route_count(s32 set)
{
    return (u16)(routes[nat_idx(set, 6)].numPoints >> 16);
}

/* ---- thunk gathers */
/* a route's point list as the typed pointer the loader hands out (routes[k].points; NULL: none) */
static inline const void *nt_points_addr(const void *points) { return points; }

/* gather `n` points of the list at the N64 address `addr`, `stride` bytes apart */
static inline RoadPointV *nt_get_points_stride_n64(u32 addr, s32 n, u32 stride)
{
    RoadPointV *p = (RoadPointV *)calloc((size_t)(n > 0 ? n : 1), sizeof *p);
    s32 i;
    for (i = 0; i < n; i++) {
        p[i].x = nt_get_s16(addr + stride * (u32)i);
        p[i].y = nt_get_s16(addr + stride * (u32)i + 2);
        p[i].z = nt_get_s16(addr + stride * (u32)i + 4);
    }
    return p;
}

/* gather `n` points of a typed list (NULL: the gather of address 0) */
static inline RoadPointV *nt_get_points_stride(const void *points, s32 n, u32 stride)
{
    return nt_get_points_stride_n64(points ? nat_map_n64(points) : 0, n, stride);
}

static inline RoadPointV *nt_get_points(u32 addr, s32 n) { return nt_get_points_stride_n64(addr, n, 6); }

/* the road descriptors of road_graph (the address word of the state); count is road_graph.branch_count for a caller that reads it,
 * else 256 (branch_count is a u8: the most a descriptor index can name); with_points also gathers every point list */
static inline void nt_road_gather(RoadView *v, int with_points, s32 count)
{
    u32 base = nat_map_n64(road_graph.branches);
    s32 i;
    v->count = count;
    v->branch = (RoadBranchV *)calloc((size_t)(v->count > 0 ? v->count : 1), sizeof(RoadBranchV));
    for (i = 0; i < v->count; i++) {
        u32 a = base + 16u * (u32)i;
        RoadBranchV *b = &v->branch[i];
        b->type = nt_get_u8(a);
        b->next = (s8)nt_get_u8(a + 1);
        b->next_pos = nt_get_u16(a + 2);
        b->prev = (s8)nt_get_u8(a + 4);
        b->prev_pos = nt_get_u16(a + 6);
        b->section = (s8)nt_get_u8(a + 8);
        b->num_points = nt_get_u16(a + 10);
        if (with_points)
            b->points = nt_get_points(nt_word(a + 12), b->num_points);
    }
}

static inline void nt_road_free(RoadView *v)
{
    s32 i;
    for (i = 0; i < v->count; i++)
        free((void *)v->branch[i].points);
    free(v->branch);
}

static inline const RoadBranchV *road_branch(const RoadView *v, s32 i)
{
    return &v->branch[nat_idx(i, (u32)v->count)];
}

/* game/track/road_node_walk_check.c */
s32 road_node_walk_check(const RoadView *road, s32 node, s32 depth);

#endif
