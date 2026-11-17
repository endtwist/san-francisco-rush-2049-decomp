/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : race_check_checkpoints
 *   ROM addr : 0x800F8EC8   size: 1024 bytes   image: game (0x80086A50)
 *   subsystem: race
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_car_checkpoints/race_check_checkpoints.c (byte-matched; lock src/blob/groups/frontier_car_checkpoints/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/race/race_check_checkpoints.c (see docs/058). */
#include "pp_rt.h"

void pp_race_check_checkpoints(void);

/* race_check_checkpoints @ 0x800F8EC8: mechanically ported by port.py */
void pp_race_check_checkpoints(void)
{
    PP_FRAME(_fp, 40);
    {
        f32 cent_dist;
        s16 i;
        s16 index;
        s32 side;
        f32 plane;
        u32 gc;
        u32 prev;
        u32 m;
        for (index = 0; index < pp_ld_s16(0x801543CAu); index++)
            {
                gc = 0x80152818u + (u32)index * 952u;
                prev = 0x80152218u + (u32)index * 12u;
                pp_st_f32(_fp + 12 + 0 * 4u, pp_ld_f32(gc + 8 /*.pos*/ + 0 * 4u) - pp_ld_f32(prev + 0 * 4u));
                pp_st_f32(_fp + 12 + 1 * 4u, pp_ld_f32(gc + 8 /*.pos*/ + 1 * 4u) - pp_ld_f32(prev + 1 * 4u));
                pp_st_f32(_fp + 12 + 2 * 4u, pp_ld_f32(gc + 8 /*.pos*/ + 2 * 4u) - pp_ld_f32(prev + 2 * 4u));
                ({ u32 _t1 = gc + 264 /*.distance*/; pp_st_f32(_t1, pp_ld_f32(_t1) + pp_call_f(0x8008B3C8u, "i", "vec3_length", 1, pp_ai(_fp + 12))); });
                pp_st_f32(prev + 0 * 4u, pp_ld_f32(gc + 8 /*.pos*/ + 0 * 4u));
                pp_st_f32(prev + 1 * 4u, pp_ld_f32(gc + 8 /*.pos*/ + 1 * 4u));
                pp_st_f32(prev + 2 * 4u, pp_ld_f32(gc + 8 /*.pos*/ + 2 * 4u));
                if ((pp_ld_u8(0x80153E88u + (u32)index * 8u + 7 /*.type*/) == 0 || pp_ld_u8(0x80153E88u + (u32)index * 8u + 7 /*.type*/) == 6) && pp_ld_s8(gc + 856 /*.crashed*/) == 0)
                    {
                        m = 0x8014A250u + (u32)index * 2056u;
                        if (pp_ld_s16(m + 1732 /*.moving*/) == -1)
                            {
                                pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(gc + 8 /*.pos*/ + 0 * 4u) - pp_ld_f32(0x80151CF4u + (u32)pp_ld_s16(m + 2020 /*.next_cp*/) * 80u + 0 /*.pos*/ + 0 * 4u));
                                pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(gc + 8 /*.pos*/ + 1 * 4u) - pp_ld_f32(0x80151CF4u + (u32)pp_ld_s16(m + 2020 /*.next_cp*/) * 80u + 0 /*.pos*/ + 1 * 4u));
                                pp_st_f32(_fp + 0 + 2 * 4u, pp_ld_f32(gc + 8 /*.pos*/ + 2 * 4u) - pp_ld_f32(0x80151CF4u + (u32)pp_ld_s16(m + 2020 /*.next_cp*/) * 80u + 0 /*.pos*/ + 2 * 4u));
                                plane = (pp_ld_f32(_fp + 0 + 0 * 4u) * pp_ld_f32(0x80151CF4u + (u32)pp_ld_s16(m + 2020 /*.next_cp*/) * 80u + 12 /*.normal*/ + 0 * 4u) + pp_ld_f32(_fp + 0 + 1 * 4u) * pp_ld_f32(0x80151CF4u + (u32)pp_ld_s16(m + 2020 /*.next_cp*/) * 80u + 12 /*.normal*/ + 1 * 4u)) + pp_ld_f32(_fp + 0 + 2 * 4u) * pp_ld_f32(0x80151CF4u + (u32)pp_ld_s16(m + 2020 /*.next_cp*/) * 80u + 12 /*.normal*/ + 2 * 4u);
                                if (plane < 0.0f)
                                    {
                                        side = -1;
                                    }
                                else
                                    {
                                        side = 1;
                                    }
                                if (side != pp_ld_s8(m + 2025 /*.side*/))
                                    {
                                        pp_st_s8(m + 2025 /*.side*/, (s8)side);
                                        if (pp_ld_f32(_fp + 0 + 0 * 4u) * pp_ld_f32(_fp + 0 + 0 * 4u) + pp_ld_f32(_fp + 0 + 2 * 4u) * pp_ld_f32(_fp + 0 + 2 * 4u) < (f32)pp_ld_s32(0x80151CF4u + (u32)pp_ld_s16(m + 2020 /*.next_cp*/) * 80u + 24 /*.radius*/))
                                            {
                                                cent_dist = plane / (plane - pp_ld_f32(0x801527E8u + (u32)index * 4u));
                                                cent_dist = pp_ld_f32(0x8002EB94u) * cent_dist;
                                                pp_call_v(0x800D24C8u, "if", "race_countdown_display", 2, pp_ai(m), pp_af(pp_ld_f32(gc + 4 /*.time*/) - cent_dist));
                                            }
                                    }
                                pp_st_f32(0x801527E8u + (u32)index * 4u, plane);
                            }
                    }
            }
        if (pp_ld_s32(0x8014A110u) == 1)
            {
                return;
            }
        pp_call_v(0x800ECC18u, "", "world_gravity_apply", 0);
        pp_call_v(0x800D1AB0u, "", "race_rank_update", 0);
        if (pp_ld_f32(0x80152018u) != 0.0f && pp_ld_f32(0x8002EB90u) - pp_ld_f32(0x80152018u) > 3.0f)
            {
                pp_st_f32(0x80152018u, 0.0f);
            }
        if (pp_ld_s16(0x80153FD2u) == 1 && pp_ld_s8(0x80152818u + pp_ld_u8(0x8014A118u) * 952u + 238 /*.blocked*/) == 0 && !(pp_ld_u32(0x801174B4u) & 8))
            {
                if (pp_ld_s8(0x80152031u) == 0 && pp_ld_f32(0x80152018u) == 0.0f)
                    {
                        pp_st_f32(0x80152018u, pp_ld_f32(0x8002EB90u));
                        (s32)pp_call_i(0x800B61A8u, "iiii", "sfx_play", 4, pp_ai(16), pp_ai((u32)(s32)pp_ld_u8(0x8014A118u)), pp_ai(1), pp_ai(1));
                    }
                pp_st_s8(0x80152031u, 1);
            }
        else
            {
                pp_st_s8(0x80152031u, 0);
            }
    }
}

PPRet pp_thunk_race_check_checkpoints(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_race_check_checkpoints();
    return r;
}
const PPPortInfo pp_info_race_check_checkpoints = { "race_check_checkpoints", 0x800F8EC8u, "", 'v', 32, pp_thunk_race_check_checkpoints, 'g' };
