/*
 * nat_track_u5.h -- the bounds of the collision polygon table and the polygon lists of the loaded road (trk_surface_probe, world_raycast).
 */
#ifndef NAT_TRACK_U5_H
#define NAT_TRACK_U5_H
#include "native/nat_track_b5.h"

#define U5_LIST_BYTES 131584  /* a list offset is 17 bits; one length byte and the runs follow it */

/* The polygons a list can name: a decoded run value is 13 bits and a run adds at most 7, so no index reaches 8200. The table of the road is
 * shorter; an index past it reads the words that follow the table, as the original does (the vertices). */
static inline s32 nt_poly_count(void)
{
    return 8200;
}

#endif
