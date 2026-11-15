/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800F8EC8
 *   ROM addr : 0x800F8EC8   size: 1024 bytes   image: game (0x80086A50)
 *   subsystem: race
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_car_checkpoints/func_800F8EC8.c (byte-matched; lock src/blob/groups/frontier_car_checkpoints/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800F8EC8.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800F8EC8(void);

/* func_800F8EC8 @ 0x800F8EC8: mechanically ported by port.py */
void pp_func_800F8EC8(void)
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
        for ((index = (s16)(((s16)(0)))); (((s32)(index)) < ((s32)(pp_ld_s16(0x801543CAu)))); (index++))
            {
                (gc = (u32)((0x80152818u + (u32)(index) * 952u)));
                (prev = (u32)((0x80152218u + (u32)(index) * 12u)));
                pp_st_f32(((_fp + 12) + (u32)(0) * 4u), (pp_ld_f32(((gc + 8 /*.pos*/) + (u32)(0) * 4u)) - pp_ld_f32((prev + (u32)(0) * 4u))));
                pp_st_f32(((_fp + 12) + (u32)(1) * 4u), (pp_ld_f32(((gc + 8 /*.pos*/) + (u32)(1) * 4u)) - pp_ld_f32((prev + (u32)(1) * 4u))));
                pp_st_f32(((_fp + 12) + (u32)(2) * 4u), (pp_ld_f32(((gc + 8 /*.pos*/) + (u32)(2) * 4u)) - pp_ld_f32((prev + (u32)(2) * 4u))));
                ({ u32 _t1 = (gc + 264 /*.distance*/); pp_st_f32(_t1, (f32)((f32)pp_ld_f32(_t1) + (f32)(pp_call_f(0x8008B3C8u, "i", "func_8008B3C8", 1, pp_ai((u32)((_fp + 12))))))); });
                pp_st_f32((prev + (u32)(0) * 4u), pp_ld_f32(((gc + 8 /*.pos*/) + (u32)(0) * 4u)));
                pp_st_f32((prev + (u32)(1) * 4u), pp_ld_f32(((gc + 8 /*.pos*/) + (u32)(1) * 4u)));
                pp_st_f32((prev + (u32)(2) * 4u), pp_ld_f32(((gc + 8 /*.pos*/) + (u32)(2) * 4u)));
                if (((((((s32)(pp_ld_u8(((0x80153E88u + (u32)(index) * 8u) + 7 /*.type*/)))) == 0) || (((s32)(pp_ld_u8(((0x80153E88u + (u32)(index) * 8u) + 7 /*.type*/)))) == 6))) && (((s32)(pp_ld_s8((gc + 856 /*.crashed*/)))) == 0)))
                    {
                        (m = (u32)(((u32)(((((u32)(0x8014A250u)) + (((u32)(index)) * 2056u)))))));
                        if ((((s32)(pp_ld_s16((m + 1732 /*.moving*/)))) == (-1)))
                            {
                                pp_st_f32(((_fp + 0) + (u32)(0) * 4u), (pp_ld_f32(((gc + 8 /*.pos*/) + (u32)(0) * 4u)) - pp_ld_f32((((0x80151CF4u + (u32)(pp_ld_s16((m + 2020 /*.next_cp*/))) * 80u) + 0 /*.pos*/) + (u32)(0) * 4u))));
                                pp_st_f32(((_fp + 0) + (u32)(1) * 4u), (pp_ld_f32(((gc + 8 /*.pos*/) + (u32)(1) * 4u)) - pp_ld_f32((((0x80151CF4u + (u32)(pp_ld_s16((m + 2020 /*.next_cp*/))) * 80u) + 0 /*.pos*/) + (u32)(1) * 4u))));
                                pp_st_f32(((_fp + 0) + (u32)(2) * 4u), (pp_ld_f32(((gc + 8 /*.pos*/) + (u32)(2) * 4u)) - pp_ld_f32((((0x80151CF4u + (u32)(pp_ld_s16((m + 2020 /*.next_cp*/))) * 80u) + 0 /*.pos*/) + (u32)(2) * 4u))));
                                (plane = (f32)((((pp_ld_f32(((_fp + 0) + (u32)(0) * 4u)) * pp_ld_f32((((0x80151CF4u + (u32)(pp_ld_s16((m + 2020 /*.next_cp*/))) * 80u) + 12 /*.normal*/) + (u32)(0) * 4u))) + (pp_ld_f32(((_fp + 0) + (u32)(1) * 4u)) * pp_ld_f32((((0x80151CF4u + (u32)(pp_ld_s16((m + 2020 /*.next_cp*/))) * 80u) + 12 /*.normal*/) + (u32)(1) * 4u)))) + (pp_ld_f32(((_fp + 0) + (u32)(2) * 4u)) * pp_ld_f32((((0x80151CF4u + (u32)(pp_ld_s16((m + 2020 /*.next_cp*/))) * 80u) + 12 /*.normal*/) + (u32)(2) * 4u))))));
                                if ((plane < 0x0.0p+0f))
                                    {
                                        (side = (s32)((-1)));
                                    }
                                else
                                    {
                                        (side = (s32)(1));
                                    }
                                if ((side != ((s32)(pp_ld_s8((m + 2025 /*.side*/))))))
                                    {
                                        pp_st_s8((m + 2025 /*.side*/), ((s8)(side)));
                                        if ((((pp_ld_f32(((_fp + 0) + (u32)(0) * 4u)) * pp_ld_f32(((_fp + 0) + (u32)(0) * 4u))) + (pp_ld_f32(((_fp + 0) + (u32)(2) * 4u)) * pp_ld_f32(((_fp + 0) + (u32)(2) * 4u)))) < ((f32)(pp_ld_s32(((0x80151CF4u + (u32)(pp_ld_s16((m + 2020 /*.next_cp*/))) * 80u) + 24 /*.radius*/))))))
                                            {
                                                (cent_dist = (f32)((plane / ((plane - pp_ld_f32((0x801527E8u + (u32)(index) * 4u)))))));
                                                (cent_dist = (f32)((pp_ld_f32(0x8002EB94u) * cent_dist)));
                                                pp_call_v(0x800D24C8u, "if", "race_countdown_display", 2, pp_ai((u32)(m)), pp_af((pp_ld_f32((gc + 4 /*.time*/)) - cent_dist)));
                                            }
                                    }
                                pp_st_f32((0x801527E8u + (u32)(index) * 4u), plane);
                            }
                    }
            }
        if ((pp_ld_s32(0x8014A110u) == 1))
            {
                return;
            }
        pp_call_v(0x800ECC18u, "", "world_gravity_apply", 0);
        pp_call_v(0x800D1AB0u, "", "func_800D1AB0", 0);
        if (((pp_ld_f32(0x80152018u) != 0x0.0p+0f) && ((pp_ld_f32(0x8002EB90u) - pp_ld_f32(0x80152018u)) > 0x1.8000000000000p+1f)))
            {
                pp_st_f32(0x80152018u, 0x0.0p+0f);
            }
        if ((((((s32)(pp_ld_s16(0x80153FD2u))) == 1) && (((s32)(pp_ld_s8(((0x80152818u + (u32)(pp_ld_u8(0x8014A118u)) * 952u) + 238 /*.blocked*/)))) == 0)) && (!((pp_ld_u32(0x801174B4u) & ((u32)(8)))))))
            {
                if (((((s32)(pp_ld_s8(0x80152031u))) == 0) && (pp_ld_f32(0x80152018u) == 0x0.0p+0f)))
                    {
                        pp_st_f32(0x80152018u, pp_ld_f32(0x8002EB90u));
                        ((s32)pp_call_i(0x800B61A8u, "iiii", "func_800B61A8", 4, pp_ai((u32)(16)), pp_ai((u32)(((s32)(pp_ld_u8(0x8014A118u))))), pp_ai((u32)(1)), pp_ai((u32)(((u8)(1))))));
                    }
                pp_st_s8(0x80152031u, ((s8)(1)));
            }
        else
            {
                pp_st_s8(0x80152031u, ((s8)(0)));
            }
    }
}

PPRet pp_thunk_func_800F8EC8(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800F8EC8();
    return r;
}
const PPPortInfo pp_info_func_800F8EC8 = { "func_800F8EC8", 0x800F8EC8u, "", 'v', 32, pp_thunk_func_800F8EC8, 'g' };
