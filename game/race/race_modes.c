/*
 * race_route_progress — mode-5 progress along the route.
 *
 * Finds the route point closest to record 0's position among the route points
 * (s16 x, y, z, stride 6), rounds to the even segment start, steps one segment back
 * when record 0 is behind it, and keeps the maximum progress in s16 0x8014AA14.
 * The best index is not set before the search. With no route points, or none closer
 * than the initial distance, the ROM uses whatever that stack slot holds; the C
 * reads the same slot on purpose.
 *
 * ROM: 0x800D169C (556 bytes)
 */
#include "runtime/pp_rt.h"
#include "race/race.h"
#include "state.h"
#include "records.h"

#define G_ROUTE_N     0x801407F0u   /* u16 route point count */
#define G_ROUTE_PTS   0x801407F4u   /* u32 -> s16[3] points, stride 6 */
#define G_FAR         0x80124174u   /* f32 initial best distance */
#define G_REC0_POS    0x80152820u   /* f32[3] record 0 position */
#define G_PROGRESS    0x8014AA14u   /* s16 furthest segment reached */

static void progress_max(s32 idx)
{
    if (LD(cars, 0, path_node) < idx) ST(cars, 0, path_node, (s16)idx);
}

void race_route_progress(void)
{
    PP_FRAME(fp, 0x68);
    s32 n = LD(g_map_net);
    f32 x = pp_ld_f32(G_REC0_POS), y = LD(game_car, 0, pos[1]), z = LD(game_car, 0, pos[2]);
    f32 best = LD(far_124174);
    if (n > 0) {
        s32 idx = pp_ld_s32(fp + 0x60);          /* stale stack slot (see header) */
        u32 pt = LD(route_pts);
        for (s32 i = 0; i < n; i++, pt += 6) {
            f32 dx = (f32)LDR(heap_80097798_1248, pt, pos_x) - x;
            f32 dy = (f32)LDR(heap_80097798_1248, pt, pos_y) - y;
            f32 dz = (f32)LDR(heap_80097798_1248, pt, pos_z) - z;
            f32 d = dx * dx + dy * dy + dz * dz;
            if (d < best) { best = d; idx = i; }
        }
        pp_st_s32(fp + 0x60, idx);
    }
    s32 idx = pp_ld_s32(fp + 0x60);
    if (idx & 1) { progress_max(idx - 1); return; }

    u32 p = LD(route_pts) + (u32)idx * 6u;
    f32 v0 = (f32)pp_ld_s16(p + 6) - (f32)LDR(heap_80097798_1248, p, pos_x);
    f32 v1 = (f32)pp_ld_s16(p + 8) - (f32)LDR(heap_80097798_1248, p, pos_y);
    f32 v2 = (f32)pp_ld_s16(p + 10) - (f32)LDR(heap_80097798_1248, p, pos_z);
    f32 w0 = pp_ld_f32(G_REC0_POS) - (f32)LDR(heap_80097798_1248, p, pos_x);
    f32 w1 = LD(game_car, 0, pos[1]) - (f32)LDR(heap_80097798_1248, p, pos_y);
    f32 w2 = LD(game_car, 0, pos[2]) - (f32)LDR(heap_80097798_1248, p, pos_z);
    f32 dot = v2 * w2 + (v0 * w0 + v1 * w1);
    if (dot < 0.0f && idx > 0) idx -= 2;
    progress_max(idx);
}
