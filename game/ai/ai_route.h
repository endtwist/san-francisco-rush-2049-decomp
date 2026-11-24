/*
 * ai_route.h -- the route data the AI functions read: the points of a route and the table of the AI's float constants.
 *
 * A route's points are a loader-owned run behind routes[k].points (8 bytes each: x, y, z, speed, type); the model's pointer reaches the first record only,
 * so a point is read through its address. The checkpoint rows hold the first point of each path and the point count each path has reached by that row
 * (ai_checkpoint_reach).
 *
 * ROM: none (C helper)
 */
#ifndef GC_AI_ROUTE_H
#define GC_AI_ROUTE_H
#include <stddef.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"
#include "native/nat_track_b6.h"
#include "native/loaders/nl_gen.h"

/* the navigation record keeps the car's point index and path in the high halves of the words nav_point and route (the low half of route is the preferred path) */
static inline s16 point_of(const CarData *g) { return (s16)((u32)g->nav_point >> 16); }
static inline void point_set(CarData *g, s16 v) { g->nav_point = (s32)(((u32)(u16)v << 16) | ((u32)g->nav_point & 0xFFFFu)); }
static inline s16 path_of(const CarData *g) { return (s16)((u32)g->route >> 16); }
static inline s16 preferred_path_of(const CarData *g) { return (s16)((u32)g->route & 0xFFFFu); }

/* the point `index` of route `path` */
static inline NlRoutePt8 ai_route_point(s32 path, s32 index)
{
    u32 k = nat_idx(path, 4);
    u32 base = routes[k].points ? nat_map_n64(routes[k].points) : 0;
    u32 at = base + 8u * (u32)index;
    NlRoutePt8 pt;

    pt.x = nt_get_s16(at);
    pt.y = nt_get_s16(at + 2);
    pt.z = nt_get_s16(at + 4);
    pt.speed = nt_get_u8(at + 6);
    pt.type = nt_get_u8(at + 7);
    return pt;
}

/* the point count path `path` has reached at checkpoint row `c`: second_point_rest[1..3] for paths 0 to 2, then the row's index member, which follows them */
_Static_assert(offsetof(Checkpoint, index) == offsetof(Checkpoint, second_point_rest) + 4 * sizeof(s16), "Checkpoint.index follows raw_2E");
static inline s16 ai_checkpoint_reach(const Checkpoint *c, s32 path)
{
    switch (path) {
    case 0: return c->second_point_rest[1];
    case 1: return c->second_point_rest[2];
    case 2: return c->second_point_rest[3];
    case 3: return c->index;
    }
    __builtin_trap();
}

/* the entries of ai_path_consts (the float constants of the AI) */
enum {
    AI_STEER_MIN_SPEED,        /* a car slower than this is not steered by the target */
    AI_SPEED_FLAG_UNIT,        /* a route point's speed byte times this is its speed */
    AI_SLOW_TARGET_X,          /* the factor the target's x takes when the car is slower than half the point's speed */
    AI_AVOID_RAMP,             /* slope of the avoidance factor between 20 and 100 units ahead */
    AI_AVOID_RANGE_SQ,         /* other cars farther than this (squared) are ignored */
    AI_AVOID_CLOSE,            /* the avoidance factor of a car less than 20 units ahead */
    AI_AVOID_NUDGE_LIMIT,      /* below this factor the target is nudged to the side by a fixed amount */
    AI_SPEED_CUT_FIRST,        /* the share of the avoidance the target speed gives up with no previous target */
    AI_TARGET_X_KEEP,          /* the factor the target's x takes at a point of type 5 or after a respawn */
    AI_SPEED_CUT_TYPE_2,       /* the same at a point of type 2 */
    AI_BLEND_NEW,              /* weight of the new x in the blend at a point of type 1 */
    AI_BLEND_PREVIOUS,         /* weight of the previous x in that blend */
    AI_SPEED_CUT_TYPE_1,       /* the same at a point of type 1 */
    AI_NEAREST_START,          /* the distance the nearest-point search starts from (a squared distance) */
    AI_HEADING_MIN_SQ,         /* below this squared horizontal speed the car has no heading */
    AI_SPEED_MATCH_TOLERANCE,  /* the squared speed difference that still scores for a matching speed */
    AI_LINE_MIN_LENGTH,        /* the shortest segment the distance to the line is measured on */
    AI_LINE_DISTANCE_SCALE,    /* score lost per unit of distance to the line */
    AI_SPEED_FLAG_UNIT_SCORE   /* the speed of a point's speed byte, as the path score uses it */
};

#endif
