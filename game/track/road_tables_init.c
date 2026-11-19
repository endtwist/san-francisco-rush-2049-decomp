/*
 * road_tables_init — sets up pointers to the road data tables.
 *
 * The road resource starts with a header of six counts (u16, big endian). The tables follow it back to
 * back: 132-byte records (the segments), 20-byte records (the collision grid), 24-byte (polygons),
 * 8-byte (vertices), 32-byte (moving collision items, count also stored in movcoll_item_count) and a
 * byte table (vertex indices) with the polygon lists after it. The header pointer is also kept in
 * chase_cam_target (the word at 0x801526F0).
 *
 * The resource is a typed parameter: the loaded block as bytes (the registry thunk makes the block from
 * the header word of the state and registers it at its address). The table pointers the game keeps are
 * addresses of places inside that block.
 *
 * ROM: 0x800AB638 (212 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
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
    chase_cam_target = (heap_80097798_351456 *)road;
    segs = road + 16;
    g_segs.unk_0 = nat_map_n64(segs);
    grid = segs + (u32)(count[0] * 132);
    g_grid_base = nat_map_n64(grid);
    polys = grid + (u32)(count[1] * 20);
    g_polys = (CollPoly *)polys;
    verts = polys + (u32)(count[2] * 24);
    g_verts = (void *)verts;
    items = verts + (u32)(count[3] * 8);
    movcoll_items = (void *)items;
    movcoll_item_count.unk_0_0 = count[4];
    vidx = items + (u32)(count[4] * 32);
    g_vidx = nat_map_n64(vidx);
    g_polylists = nat_map_n64(vidx + (u32)(s32)count[5]);
}

PPRet pp_thunk_road_tables_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        u32 hdr = nat_peek_u32(0x801526DCu);
        u8 head[16];
        u16 n[6];
        u32 size;
        u8 *block;
        s32 i;

        nt_get(hdr, head, 12);
        for (i = 0; i < 6; i++)
            n[i] = (u16)((head[2 * i] << 8) | head[2 * i + 1]);
        size = 16u + (u32)(n[0] * 132) + (u32)(n[1] * 20) + (u32)(n[2] * 24) + (u32)(n[3] * 8) + (u32)(n[4] * 32) + (u32)n[5] + 8u;
        block = (u8 *)calloc(1, size);
        memcpy(block, head, 12);
        nat_foreign_add(hdr, size, block, size, 0, 0, "road");
        road_tables_init(block);
        /* the pointers into the block go back to the state as the addresses they name: tokens, as the import makes them for a block it does not own */
        {
            u32 polys = nat_map_n64(g_polys), verts = nat_map_n64(g_verts), items = nat_map_n64(movcoll_items), head_n64 = nat_map_n64(chase_cam_target);

            nat_foreign_remove(block);
            g_polys = (CollPoly *)nat_map_host(polys);
            g_verts = nat_map_host(verts);
            movcoll_items = nat_map_host(items);
            chase_cam_target = (heap_80097798_351456 *)nat_map_host(head_n64);
        }
        free(block);
    }
    return r;
}
const PPPortInfo pp_info_road_tables_init = { "road_tables_init", 0x800AB638u, "", 'v', 32, pp_thunk_road_tables_init, 'g' };
