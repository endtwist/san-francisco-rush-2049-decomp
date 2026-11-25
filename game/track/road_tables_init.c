/*
 * road_tables_init — sets up pointers to the road data tables.
 *
 * The road resource starts with a header of six counts (u16, big endian). The tables follow it back to
 * back: the segments, the collision grid, the polygons, the vertices, the moving collision items (count
 * also stored in movcoll_item_count) and a byte table of vertex indices with the polygon lists after it.
 * The header pointer is also kept in chase_cam_target. The resource is a typed parameter: the loaded block
 * as bytes. The table pointers the game keeps are places inside that block.
 *
 * ROM: 0x800AB638 (212 bytes)
 */
#include "native/types.h"
#include "native/nat_track_b5.h"

void road_tables_init(const u8 *road);

void road_tables_init(const u8 *road)
{
    u16 count[6];
    const u8 *segs;
    const u8 *grid;
    const u8 *polys;
    const u8 *verts;
    const u8 *items;
    const u8 *vidx;
    s32 i;

    for (i = 0; i < 6; i++)
        count[i] = (u16)((road[2 * i] << 8) | road[2 * i + 1]);
    chase_cam_target = (RoadResource *)road;
    segs = road + 16;
    g_segs.table_addr = nat_map_n64(segs);
    grid = segs + (u32)(count[0] * 132);
    g_grid_base = nat_map_n64(grid);
    polys = grid + (u32)(count[1] * 20);
    g_polys = (CollPoly *)polys;
    verts = polys + (u32)(count[2] * 24);
    g_verts = (void *)verts;
    items = verts + (u32)(count[3] * 8);
    movcoll_items = (void *)items;
    movcoll_item_count.count = count[4];
    vidx = items + (u32)(count[4] * 32);
    g_vidx = nat_map_n64(vidx);
    g_polylists = nat_map_n64(vidx + (u32)(s32)count[5]);
    coll_road_loaded();     /* a new road: the kept views of the old one's grid and segments go */
}
