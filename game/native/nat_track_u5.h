/*
 * nat_track_u5.h -- gathers of the collision polygon table and the polygon lists for the thunks of trk_surface_probe and world_raycast
 * (round 4, U5). Like nat_track_b5.h: the road resource has no typed members in the model, so a converted function takes the table as a
 * typed array and the registry thunk gathers it for the call. Game code never uses these.
 */
#ifndef NAT_TRACK_U5_H
#define NAT_TRACK_U5_H
#include <stdlib.h>
#include "native/nat_track_b5.h"

#define U5_LIST_BYTES 131584  /* a list offset is 17 bits; one length byte and the runs follow it */

/* n bytes at N64 address addr, reading each state word once */
static inline void nt_get_fast(u32 addr, u8 *dst, u32 n)
{
    u32 i = 0;

    while (i < n) {
        u32 a = addr + i;
        u32 w = nt_word(a & ~3u);
        u32 k;

        for (k = a & 3u; k < 4 && i < n; k++, i++)
            dst[i] = (u8)(w >> (24 - 8 * k));
    }
}

/* the number of polygons of the loaded road: the vertex table follows the polygon table (road_tables_init) */
static inline s32 nt_poly_count(void)
{
    u32 polys = g_polys ? nat_map_n64(g_polys) : 0;
    u32 verts = g_verts ? nat_map_n64(g_verts) : 0;

    if (polys == 0 || verts <= polys || (verts - polys) / 24u > 65535u)
        return 0;
    return (s32)((verts - polys) / 24u);
}

/* gather n polygons from N64 address base */
static inline CollPoly *nt_get_polys(u32 base, s32 n)
{
    CollPoly *g = (CollPoly *)calloc((size_t)(n > 0 ? n : 1), sizeof *g);
    u8 *raw = (u8 *)malloc((size_t)(n > 0 ? n : 1) * 24u);
    s32 k, j;

    nt_get_fast(base, raw, (u32)(n > 0 ? n : 0) * 24u);
    for (k = 0; k < n; k++) {
        const u8 *p = raw + 24 * k;

        g[k].type = (u16)((p[0] << 8) | p[1]);
        g[k].cnt = (u16)((p[2] << 8) | p[3]);
        for (j = 0; j < 9; j++)
            g[k].body[j] = (s16)((p[4 + 2 * j] << 8) | p[5 + 2 * j]);
        g[k].off = (s16)((p[22] << 8) | p[23]);
    }
    free(raw);
    return g;
}

#endif
