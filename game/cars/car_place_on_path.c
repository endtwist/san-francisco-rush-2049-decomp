/*
 * car_place_on_path — places a car on the track at its start or
 * respawn point.
 *
 * mode 0 puts the car at a start position and sets its speed to 0.
 * With bit 3 of debug_flags set, it uses the section index at 0x80154348:
 * takes the car's current and next section and the route point of its
 * player. In game_mode 4 or 6 it takes the position and orientation from
 * the start-slot record (section table 0x80151CE8, 80-byte entries, slots
 * in the order 0, 2, 1, 3) and builds a normalised heading matrix.
 * Otherwise it uses the track point of the car's current section. mode 2
 * restores the saved position and saved speed. Other modes do nothing.
 * The callbackFlag argument is not used.
 *
 * ROM: 0x800C4F68 (1416 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

void pp_car_place_on_path(s16 mode, u32 state, u32 callbackFlag);

void pp_car_place_on_path(s16 mode, u32 state, u32 callbackFlag)
{
    {
        s32 i;
        s32 index;
        u32 player;
        if (mode == 0)
            {
                if (LD(g_gstate) & 8)
                    {
                        car_orient_on_path(1, (s32)pp_ld_s16(0x80154348u), -1, state + 1656 /*Vehicle2056.matrix*/);
                        for (i = LD(cp_hdr.count) - 1; i >= 0; i--)
                            {
                                if (pp_ld_s16(0x80154348u) >= LD(checkpoints, i, node))
                                    {
                                        pp_st_s16(state + 2018 /*Vehicle2056.current*/, (s16)i);
                                        if (pp_ld_s16(state + 2018 /*Vehicle2056.current*/) + 1 == LD(cp_hdr.count))
                                            index = LD(cp_hdr.loop_checkpoint);
                                        else
                                            index = pp_ld_s16(state + 2018 /*Vehicle2056.current*/) + 1;
                                        pp_st_s16(state + 2020 /*Vehicle2056.next*/, (s16)index);
                                        break;
                                    }
                            }
                        path_nearest_point_set(state, (s16)-1, pp_ld_s16(0x80154348u));
                        player = 0x80152818u + (u32)pp_ld_s16(state + 1990 /*Vehicle2056.player*/) * 952u;
                        pp_st_f32(state + 1644 /*Vehicle2056.position*/ + 0 * 4u, (f32)pp_ld_s16(LD(routes, pp_ld_s16(player + 788 /*Player.region*/ + 40 /*Region.path*/), points) + (u32)pp_ld_s16(player + 824 * 1u) * 8u + 0 /*SearchPoint.x*/));
                        pp_st_f32(state + 1644 /*Vehicle2056.position*/ + 1 * 4u, (f32)pp_ld_s16(LD(routes, pp_ld_s16(player + 788 /*Player.region*/ + 40 /*Region.path*/), points) + (u32)pp_ld_s16(player + 824 * 1u) * 8u + 2 /*SearchPoint.y*/));
                        pp_st_f32(state + 1644 /*Vehicle2056.position*/ + 2 * 4u, (f32)pp_ld_s16(LD(routes, pp_ld_s16(player + 788 /*Player.region*/ + 40 /*Region.path*/), points) + (u32)pp_ld_s16(player + 824 * 1u) * 8u + 4 /*SearchPoint.z*/));
                    }
                else
                    if (LD(g_game_mode) == 6 || LD(g_game_mode) == 4)
                        {
                            pp_st_f32(state + 1644 /*Vehicle2056.position*/ + 0 * 4u, pp_ld_f32(0x80151CE8u + (u32)(pp_ld_s16(state + 1990 /*Vehicle2056.player*/) == 0 ? 0 : (pp_ld_s16(state + 1990 /*Vehicle2056.player*/) == 1 ? 2 : (pp_ld_s16(state + 1990 /*Vehicle2056.player*/) == 2 ? 1 : 3))) * 80u + 12 * 1u));
                            pp_st_f32(state + 1644 /*Vehicle2056.position*/ + 1 * 4u, LD(checkpoints, pp_ld_s16(state + 1990 /*Vehicle2056.player*/) == 0 ? 0 : (pp_ld_s16(state + 1990 /*Vehicle2056.player*/) == 1 ? 2 : (pp_ld_s16(state + 1990 /*Vehicle2056.player*/) == 2 ? 1 : 3)), pos[1]));
                            pp_st_f32(state + 1644 /*Vehicle2056.position*/ + 2 * 4u, LD(checkpoints, pp_ld_s16(state + 1990 /*Vehicle2056.player*/) == 0 ? 0 : (pp_ld_s16(state + 1990 /*Vehicle2056.player*/) == 1 ? 2 : (pp_ld_s16(state + 1990 /*Vehicle2056.player*/) == 2 ? 1 : 3)), pos[2]));
                            mat3_copy(0x8011418Cu, state + 1656 /*Vehicle2056.matrix*/);
                            pp_st_f32(state + 1656 /*Vehicle2056.matrix*/ + 6 * 4u, pp_ld_f32(0x80151CE8u + (u32)(pp_ld_s16(state + 1990 /*Vehicle2056.player*/) == 0 ? 0 : (pp_ld_s16(state + 1990 /*Vehicle2056.player*/) == 1 ? 2 : (pp_ld_s16(state + 1990 /*Vehicle2056.player*/) == 2 ? 1 : 3))) * 80u + 24 * 1u));
                            pp_st_f32(state + 1656 /*Vehicle2056.matrix*/ + 7 * 4u, LD(checkpoints, pp_ld_s16(state + 1990 /*Vehicle2056.player*/) == 0 ? 0 : (pp_ld_s16(state + 1990 /*Vehicle2056.player*/) == 1 ? 2 : (pp_ld_s16(state + 1990 /*Vehicle2056.player*/) == 2 ? 1 : 3)), normal[1]));
                            pp_st_f32(state + 1656 /*Vehicle2056.matrix*/ + 8 * 4u, LD(checkpoints, pp_ld_s16(state + 1990 /*Vehicle2056.player*/) == 0 ? 0 : (pp_ld_s16(state + 1990 /*Vehicle2056.player*/) == 1 ? 2 : (pp_ld_s16(state + 1990 /*Vehicle2056.player*/) == 2 ? 1 : 3)), normal[2]));
                            pp_st_f32(state + 1656 /*Vehicle2056.matrix*/ + 6 * 4u, pp_ld_f32(state + 1656 /*Vehicle2056.matrix*/ + 6 * 4u) * -1.0f);
                            pp_st_f32(state + 1656 /*Vehicle2056.matrix*/ + 7 * 4u, 0.0f);
                            pp_st_f32(state + 1656 /*Vehicle2056.matrix*/ + 8 * 4u, pp_ld_f32(state + 1656 /*Vehicle2056.matrix*/ + 8 * 4u) * -1.0f);
                            pp_call_v(0x8008E0B8u, "i", "vec3_normalize", 1, pp_ai(state + 1656 /*Vehicle2056.matrix*/ + 6 * 4u));
                            pp_st_f32(state + 1656 /*Vehicle2056.matrix*/ + 0 * 4u, pp_ld_f32(state + 1656 /*Vehicle2056.matrix*/ + 4 * 4u) * pp_ld_f32(state + 1656 /*Vehicle2056.matrix*/ + 8 * 4u) - pp_ld_f32(state + 1656 /*Vehicle2056.matrix*/ + 7 * 4u) * pp_ld_f32(state + 1656 /*Vehicle2056.matrix*/ + 5 * 4u));
                            pp_st_f32(state + 1656 /*Vehicle2056.matrix*/ + 1 * 4u, pp_ld_f32(state + 1656 /*Vehicle2056.matrix*/ + 5 * 4u) * pp_ld_f32(state + 1656 /*Vehicle2056.matrix*/ + 6 * 4u) - pp_ld_f32(state + 1656 /*Vehicle2056.matrix*/ + 8 * 4u) * pp_ld_f32(state + 1656 /*Vehicle2056.matrix*/ + 3 * 4u));
                            pp_st_f32(state + 1656 /*Vehicle2056.matrix*/ + 2 * 4u, pp_ld_f32(state + 1656 /*Vehicle2056.matrix*/ + 3 * 4u) * pp_ld_f32(state + 1656 /*Vehicle2056.matrix*/ + 7 * 4u) - pp_ld_f32(state + 1656 /*Vehicle2056.matrix*/ + 6 * 4u) * pp_ld_f32(state + 1656 /*Vehicle2056.matrix*/ + 4 * 4u));
                            pp_call_v(0x8008E0B8u, "i", "vec3_normalize", 1, pp_ai(state + 1656 /*Vehicle2056.matrix*/));
                            car_path_point_from_section(pp_ld_s16(state + 1990 /*Vehicle2056.player*/));
                        }
                    else
                        {
                            pp_st_f32(state + 1644 /*Vehicle2056.position*/ + 0 * 4u, (f32)pp_ld_s16(LD(route_pts) + (u32)LD(checkpoints, pp_ld_s16(state + 2018 /*Vehicle2056.current*/), node) * 6u + 0 /*Position.x*/));
                            pp_st_f32(state + 1644 /*Vehicle2056.position*/ + 1 * 4u, (f32)pp_ld_s16(LD(route_pts) + (u32)LD(checkpoints, pp_ld_s16(state + 2018 /*Vehicle2056.current*/), node) * 6u + 2 /*Position.y*/));
                            pp_st_f32(state + 1644 /*Vehicle2056.position*/ + 2 * 4u, (f32)pp_ld_s16(LD(route_pts) + (u32)LD(checkpoints, pp_ld_s16(state + 2018 /*Vehicle2056.current*/), node) * 6u + 4 /*Position.z*/));
                            car_orient_on_path(1, (s32)pp_ld_s16(0x80151CE8u + (u32)pp_ld_s16(state + 2018 /*Vehicle2056.current*/) * 80u + 46 * 1u), -1, state + 1656 /*Vehicle2056.matrix*/);
                            car_path_point_from_section(pp_ld_s16(state + 1990 /*Vehicle2056.player*/));
                        }
                pp_st_f32(state + 1728 /*Vehicle2056.speed*/, 0.0f);
            }
        else
            if (mode == 2)
                {
                    pp_st_f32(state + 1644 /*Vehicle2056.position*/ + 0 * 4u, pp_ld_f32(state + 1940 /*Vehicle2056.savedPosition*/ + 0 * 4u));
                    pp_st_f32(state + 1644 /*Vehicle2056.position*/ + 1 * 4u, pp_ld_f32(state + 1940 /*Vehicle2056.savedPosition*/ + 1 * 4u));
                    pp_st_f32(state + 1644 /*Vehicle2056.position*/ + 2 * 4u, pp_ld_f32(state + 1940 /*Vehicle2056.savedPosition*/ + 2 * 4u));
                    pp_st_f32(state + 1728 /*Vehicle2056.speed*/, pp_ld_f32(state + 1812 /*Vehicle2056.savedSpeed*/));
                }
    }
}

PPRet pp_thunk_car_place_on_path(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_place_on_path((s16)a[0].v.i, a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_car_place_on_path = { "car_place_on_path", 0x800C4F68u, "iii", 'v', 32, pp_thunk_car_place_on_path, 'g' };
