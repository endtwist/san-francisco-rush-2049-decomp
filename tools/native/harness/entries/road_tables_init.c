/*
 * road_tables_init -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The entry the registry thunk was, rebuilt for the harness: the marshalling of the native parameters by hand.
 */
#include "../tools/native/harness/nat_thunk_b6.h"
#include "native/types.h"
#include "native/nat.h"
#include "../tools/native/harness/nat_ser.h"
#include "native/nat_track_b5.h"

void road_tables_init(const u8 *road);

static PPRet dc_thunk_road_tables_init(const PPArg *a)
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
        /* the pointers into the block go back to the state as the addresses they name (every table pointer road_tables_init sets): tokens, as the
         * import makes them for a block it does not own */
        {
            u32 polys = nat_map_n64(g_polys), verts = nat_map_n64(g_verts), items = nat_map_n64(movcoll_items), head_n64 = nat_map_n64(chase_cam_target);
            u32 segs = nat_map_n64(g_segs.table_addr), grid = nat_map_n64(g_grid_base), vidx = nat_map_n64(g_vidx), lists = nat_map_n64(g_polylists);

            nat_foreign_remove(block);
            g_polys = (CollPoly *)nat_map_host(polys);
            g_verts = nat_map_host(verts);
            movcoll_items = nat_map_host(items);
            chase_cam_target = (RoadResource *)nat_map_host(head_n64);
            g_segs.table_addr = (const u8 *)nat_map_host(segs);
            g_grid_base = (const u8 *)nat_map_host(grid);
            g_vidx = (const u8 *)nat_map_host(vidx);
            g_polylists = (const u8 *)nat_map_host(lists);
        }
        free(block);
    }
    return r;
}
const PPPortInfo dc_info_road_tables_init = { "road_tables_init", 0x800AB638u, "", 'v', 32, dc_thunk_road_tables_init, 'g' };