/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : race_route_progress
 *   ROM addr : 0x800D169C   size: 556 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_path_D169C/path.c (byte-matched; lock src/blob/groups/frontier_path_D169C/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/race/race_route_progress.c (see docs/058). */
#include "pp_rt.h"

void pp_race_route_progress(void);
static void pp_func_800D18C8(s32 index);

/* race_route_progress @ 0x800D169C: mechanically ported by port.py */
void pp_race_route_progress(void)
{
    PP_FRAME(_fp, 24);
    {
        s32 i;
        s32 close_index;
        f32 x;
        f32 y;
        f32 z;
        f32 dx;
        f32 dy;
        f32 dz;
        f32 dist;
        f32 c_dist;
        u32 p;
        u32 car = 0x80152818u;
        x = pp_ld_f32(0x80152818u + 0 * 952u + 8 /*Car.pos*/ + 0 * 4u);
        y = pp_ld_f32(0x80152818u + 0 * 952u + 8 /*Car.pos*/ + 1 * 4u);
        z = pp_ld_f32(0x80152818u + 0 * 952u + 8 /*Car.pos*/ + 2 * 4u);
        c_dist = (f32)1.0e20;
        for (i = 0; i < pp_ld_u16(0x801407F0u + 0 /*Route.count*/); i++)
            {
                dx = (f32)(s32)pp_ld_s16(pp_ld_u32(0x801407F0u + 4 /*Route.points*/) + (u32)i * 6u + 0 /*Point.pos*/ + 0 * 2u) - x;
                dy = (f32)(s32)pp_ld_s16(pp_ld_u32(0x801407F0u + 4 /*Route.points*/) + (u32)i * 6u + 0 /*Point.pos*/ + 1 * 2u) - y;
                dz = (f32)(s32)pp_ld_s16(pp_ld_u32(0x801407F0u + 4 /*Route.points*/) + (u32)i * 6u + 0 /*Point.pos*/ + 2 * 2u) - z;
                dist = (dx * dx + dy * dy) + dz * dz;
                if (dist < c_dist)
                    {
                        c_dist = dist;
                        close_index = i;
                    }
            }
        if (close_index & 1)
            {
                close_index--;
                pp_func_800D18C8(close_index);
                return;
            }
        p = pp_ld_u32(0x801407F0u + 4 /*Route.points*/) + (u32)close_index * 6u + 0 /*Point.pos*/;
        pp_st_f32(_fp + 0 + 0 * 4u, (f32)pp_ld_s16(p + 3 * 2u) - (f32)pp_ld_s16(p + 0 * 2u));
        pp_st_f32(_fp + 0 + 1 * 4u, (f32)pp_ld_s16(p + 4 * 2u) - (f32)pp_ld_s16(p + 1 * 2u));
        pp_st_f32(_fp + 0 + 2 * 4u, (f32)pp_ld_s16(p + 5 * 2u) - (f32)pp_ld_s16(p + 2 * 2u));
        pp_st_f32(_fp + 12 + 0 * 4u, pp_ld_f32(car + 8 /*Car.pos*/ + 0 * 4u) - (f32)(s32)pp_ld_s16(p + 0 * 2u));
        pp_st_f32(_fp + 12 + 1 * 4u, pp_ld_f32(car + 8 /*Car.pos*/ + 1 * 4u) - (f32)(s32)pp_ld_s16(p + 1 * 2u));
        pp_st_f32(_fp + 12 + 2 * 4u, pp_ld_f32(car + 8 /*Car.pos*/ + 2 * 4u) - (f32)(s32)pp_ld_s16(p + 2 * 2u));
        dx = (pp_ld_f32(_fp + 0 + 0 * 4u) * pp_ld_f32(_fp + 12 + 0 * 4u) + pp_ld_f32(_fp + 0 + 1 * 4u) * pp_ld_f32(_fp + 12 + 1 * 4u)) + pp_ld_f32(_fp + 0 + 2 * 4u) * pp_ld_f32(_fp + 12 + 2 * 4u);
        if (dx < 0.0f && close_index > 0)
            {
                close_index = close_index - 2;
            }
        pp_func_800D18C8(close_index);
    }
}

PPRet pp_thunk_race_route_progress(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_race_route_progress();
    return r;
}
const PPPortInfo pp_info_race_route_progress = { "race_route_progress", 0x800D169Cu, "", 'v', 32, pp_thunk_race_route_progress, 'g' };

static /* func_800D18C8 @ 0x800D18C8: mechanically ported by port.py */
void pp_func_800D18C8(s32 index)
{
    {
        if (pp_ld_s16(0x8014AA14u) < index)
            {
                pp_st_s16(0x8014AA14u, (s16)index);
            }
    }
}
