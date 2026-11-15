/* wave-2 ui (docs/040 A.2/B.4 behavioural identity; gamecore/wave2/ui/STATUS.md)
 *   function : game_results_input
 *   ROM addr : 0x800FF724   size: 1732 bytes   image: game
 *   source   : SFRush2049-decomp/cloud/work/large_hud_marker/compiler/root_m2c_complete.c : game_results_input (attempt, slice)
 *   oracle   : PASS 160/160 differentials on gamecore/wave2/ui/test/cases.txt
 * Written by tools/port2/ui/choose.py from a tools/port/port.py transform (or a
 * hand override in gamecore/wave2/ui/overrides/). Do not edit: fix the override. */
#include "pp_rt.h"

s32 pp_game_results_input(u32 arg0);

/* game_results_input @ 0x800FF724: mechanically ported by port.py */
s32 pp_game_results_input(u32 arg0)
{
    PP_FRAME(_fp, 8);
    {
        s32 sp68;
        s32 sp64;
        s32 sp60;
        f32 sp54;
        u32 sp2C;
        s32 sp28;
        u32 sp24;
        u32 temp_t8_2;
        s16 temp_a2;
        s16 temp_a2_2;
        s16 temp_t0;
        s16 var_a0;
        s16 var_a1;
        s32 temp_t6;
        s32 temp_t7;
        s32 temp_t8;
        s32 temp_v0_2;
        s32 temp_v1_3;
        s32 var_t2;
        s32 var_t3;
        s32 var_t4;
        s32 var_v0_2;
        s32 var_v0_3;
        s32 var_v1;
        s8 temp_t8_3;
        s8 temp_t8_4;
        s8 temp_t9;
        s8 temp_v0_4;
        s8 var_v0;
        s8 var_v1_2;
        s8 var_v1_3;
        u32 temp_t6_2;
        u32 temp_v0;
        u32 temp_v1;
        u32 temp_v1_2;
        u8 temp_v0_3;
        (temp_v0 = (u32)(pp_ld_u32((arg0 + 44 /*Sprite.selector*/))));
        (temp_t6 = (s32)(((s32)((((temp_v0 >> 4)) & ((u32)(15)))))));
        (temp_t8 = (s32)(((s32)((((temp_v0 >> 12)) & ((u32)(15)))))));
        (var_t4 = (s32)(temp_t8));
        (temp_t0 = (s16)(pp_ld_s16((0x8014A100u + (u32)(temp_t8) * 2u))));
        (temp_t7 = (s32)(((s32)((((temp_v0 >> 8)) & ((u32)(15)))))));
        (var_t2 = (s32)(((s32)((temp_v0 & ((u32)(15)))))));
        (sp64 = (s32)(((s32)((((((temp_v0 >> 16)) & ((u32)(255)))) - ((u32)(1)))))));
        (var_t3 = (s32)((((((s32)(temp_t0)) + var_t2)) - 1)));
        (sp54 = (f32)(pp_ld_f32(0x80112A9Cu)));
        if ((((s32)(pp_ld_s16(0x80151AD0u))) >= 2))
            {
                (sp54 = (f32)((pp_ld_f32(0x80112A9Cu) * 0x1.0000000000000p-1f)));
            }
        (var_a0 = (s16)(((s16)(0))));
        (var_a1 = (s16)(((s16)(0))));
        if ((var_t2 > 0))
            {
                do
                    {
                        (var_v1 = (s32)(1));
                        if ((((((s32)(temp_t0)) + ((s32)(var_a1)))) == 8))
                            {
                                (var_v1 = (s32)(0));
                            }
                        if ((var_v1 == 0))
                            {
                                (var_t3 = (s32)((s32)var_t3 + (s32)(1)));
                            }
                        else
                            {
                                (var_a0 = (s16)((s32)var_a0 + (s32)(1)));
                            }
                        (var_a1 = (s16)((s32)var_a1 + (s32)(1)));
                    }
                while ((((s32)(var_a0)) < var_t2));
            }
        (temp_t8_2 = (u32)((0x8014A118u + (u32)(var_t4) * 76u)));
        (sp2C = (u32)(temp_t8_2));
        (var_v0 = (s8)(((s8)((((s32)(pp_ld_u8((temp_t8_2 + 1 /*PlayerInput.state*/)))) == 5)))));
        if ((((((s32)(var_v0)) == 0)) && ((((temp_t6 == 0)) || ((((temp_t8_3 = (s8)(((s8)((((s32)(pp_ld_s8(((0x80149DA8u + (u32)(var_t4) * 10u) + (u32)(var_t3) * 1u)))) == 0))))), (var_v0 = (s8)(temp_t8_3))), ((((s32)(temp_t8_3)) == 0))))))))
            {
                (var_v0 = (s8)(((s8)((((var_t3 < 10)) ^ 1)))));
                if ((((s32)(var_v0)) == 0))
                    {
                        (temp_t9 = (s8)(((s8)((((s32)(pp_ld_s8((0x8015418Cu + (u32)(var_t4) * 1u)))) == 0)))));
                        (var_v0 = (s8)(temp_t9));
                        if ((((s32)(temp_t9)) == 0))
                            {
                                (var_v0 = (s8)(((s8)((((s32)(pp_ld_s16(0x8014A10Au))) < var_t2)))));
                            }
                    }
            }
        (var_v1_2 = (s8)(pp_ld_s8((arg0 + 26 /*Sprite.hidden*/))));
        if ((((s32)(var_v0)) != ((s32)(var_v1_2))))
            {
                pp_st_s8((arg0 + 26 /*Sprite.hidden*/), var_v0);
                (sp68 = (s32)(var_t4));
                (sp60 = (s32)(var_t3));
                pp_call_v(0x80094EC8u, "i", "Input_ApplyPadConfig", 1, pp_ai((u32)(arg0)));
                (var_v1_2 = (s8)(pp_ld_s8((arg0 + 26 /*Sprite.hidden*/))));
            }
        if ((((s32)(var_v1_2)) != 0))
            {
            }
        else
            {
                (sp28 = (s32)((temp_t6 != 0)));
                if ((temp_t7 != 0))
                    {
                        if ((((s32)(pp_ld_s16(0x80151AD0u))) >= 2))
                            {
                                (sp60 = (s32)(var_t3));
                                (sp68 = (s32)(var_t4));
                                pp_call_v(0x800EF5B0u, "iii", "func_800EF5B0", 3, pp_ai((u32)(arg0)), pp_ai((u32)(((u32)(0x80120234u)))), pp_ai((u32)(0)));
                            }
                        if ((pp_ld_s32((0x80154618u + (u32)(var_t4) * 4u)) != 0))
                            {
                                (temp_v1 = (u32)(((u32)(((0x80111998u + (u32)(var_t4) * 1088u) + (u32)(var_t3) * 64u)))));
                                (sp24 = (u32)(temp_v1));
                                (sp60 = (s32)(var_t3));
                                (sp68 = (s32)(var_t4));
                                pp_call_v(0x800A6244u, "iiiii", "brake_light_update", 5, pp_ai((u32)(var_t4)), pp_ai((u32)(((u32)((((u32)(temp_v1) + (u32)(48) * 1u)))))), pp_ai((u32)(((u32)((0x80150B70u + (u32)(var_t4) * 152u))))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)((_fp + 0))));
                                (var_t3 = (s32)(sp60));
                                (var_t4 = (s32)(sp68));
                                pp_st_s16((arg0 + 14 /*Sprite.x*/), ((s16)(pp_f2i_s32(((((f32)(pp_ld_s16(((_fp + 0) + (u32)(0) * 2u)))) + (((((0x1.b800000000000p+5f * sp54) * 0x1.2c00000000000p+8f)) / pp_ld_f32(0x80112AB0u)))))))));
                                pp_st_s16((arg0 + 16 /*Sprite.y*/), ((s16)((((s32)(pp_ld_s16(((_fp + 0) + (u32)(1) * 2u)))) - (pp_div_s32(((s32)(((s16)(pp_ld_s16((arg0 + 22 /*Sprite.height*/)))))), 2))))));
                                pp_st_u8((arg0 + 24 /*Sprite.alpha*/), pp_ld_u8((sp24 + (u32)(60) * 1u)));
                            }
                        else
                            {
                                (temp_v0_2 = (s32)((var_t4 * 24)));
                                pp_st_s16((arg0 + 14 /*Sprite.x*/), ((s16)((pp_ld_s32(((u32)((((u32)(((u32)(((u32)(0x80113EE0u) + (u32)((((s32)(pp_ld_s16(0x80151AD0u))) * 96)) * 1u)) + (u32)(temp_v0_2) * 1u)) - (u32)(80) * 1u))))) + 20))));
                                pp_st_s16((arg0 + 16 /*Sprite.y*/), ((s16)(((pp_ld_s32(((u32)((((u32)(((u32)(((u32)(0x80113EE0u) + (u32)((((s32)(pp_ld_s16(0x80151AD0u))) * 96)) * 1u)) + (u32)(temp_v0_2) * 1u)) - (u32)(92) * 1u))))) + ((var_t2 * 16))) + 8))));
                            }
                        if ((sp28 != 0))
                            {
                                (var_v0_2 = (s32)(10));
                                if ((((s32)(pp_ld_s16(0x80151AD0u))) == 1))
                                    {
                                        (var_v0_2 = (s32)(20));
                                    }
                                ({ u32 _t1 = (arg0 + 14 /*Sprite.x*/); pp_st_s16(_t1, (s16)((s32)pp_ld_s16(_t1) + (s32)(var_v0_2))); });
                            }
                        (sp60 = (s32)(var_t3));
                        (sp68 = (s32)(var_t4));
                        pp_call_v(0x80094EC8u, "i", "Input_ApplyPadConfig", 1, pp_ai((u32)(arg0)));
                        (temp_t6_2 = (u32)((pp_ld_u32((arg0 + 44 /*Sprite.selector*/)) & ((u32)(16773375)))));
                        pp_st_u32((arg0 + 44 /*Sprite.selector*/), temp_t6_2);
                        if ((sp28 != 0))
                            {
                                (temp_a2 = (s16)(pp_ld_s16((arg0 + 22 /*Sprite.height*/))));
                                pp_st_u32((arg0 + 44 /*Sprite.selector*/), (((temp_t6_2 & ((u32)(65535)))) | ((u32)(1835008))));
                                (sp68 = (s32)(var_t4));
                                (sp60 = (s32)(var_t3));
                                pp_call_v(0x800FE5B0u, "iiii", "stat_race_update", 4, pp_ai((u32)(arg0)), pp_ai((u32)(pp_ld_s32(0x801140E8u))), pp_ai((u32)(((s32)(temp_a2)))), pp_ai((u32)(((s32)(temp_a2)))));
                            }
                    }
                if ((pp_ld_s32((0x80154618u + (u32)(var_t4) * 4u)) != 0))
                    {
                        (temp_v1_2 = (u32)(((u32)(((0x80111998u + (u32)(var_t4) * 1088u) + (u32)(var_t3) * 64u)))));
                        (sp24 = (u32)(temp_v1_2));
                        (sp60 = (s32)(var_t3));
                        pp_call_v(0x800A6244u, "iiiii", "brake_light_update", 5, pp_ai((u32)(var_t4)), pp_ai((u32)(((u32)((((u32)(temp_v1_2) + (u32)(48) * 1u)))))), pp_ai((u32)(((u32)((0x80150B70u + (u32)(var_t4) * 152u))))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)((_fp + 0))));
                        pp_st_s16((arg0 + 14 /*Sprite.x*/), ((s16)(pp_f2i_s32(((((f32)(pp_ld_s16(((_fp + 0) + (u32)(0) * 2u)))) + (((((0x1.2c00000000000p+6f * sp54) * 0x1.2c00000000000p+8f)) / pp_ld_f32(0x80112AB0u)))))))));
                        pp_st_s16((arg0 + 16 /*Sprite.y*/), ((s16)((((s32)(pp_ld_s16(((_fp + 0) + (u32)(1) * 2u)))) - (pp_div_s32(((s32)(((s16)(pp_ld_s16((arg0 + 22 /*Sprite.height*/)))))), 2))))));
                        pp_st_u16((arg0 + 18 /*Sprite.half18*/), ((u16)(32512)));
                        if ((sp28 != 0))
                            {
                                (var_v0_3 = (s32)(10));
                                if ((((s32)(pp_ld_s16(0x80151AD0u))) == 1))
                                    {
                                        (var_v0_3 = (s32)(20));
                                    }
                                ({ u32 _t2 = (arg0 + 14 /*Sprite.x*/); pp_st_s16(_t2, (s16)((s32)pp_ld_s16(_t2) + (s32)(var_v0_3))); });
                            }
                        (temp_v0_3 = (u8)(pp_ld_u8((sp24 + (u32)(60) * 1u))));
                        if ((((s32)(temp_v0_3)) >= 255))
                            {
                                pp_st_u8((arg0 + 24 /*Sprite.alpha*/), ((u8)(254)));
                            }
                        else
                            {
                                pp_st_u8((arg0 + 24 /*Sprite.alpha*/), temp_v0_3);
                            }
                        (var_v1_3 = (s8)(pp_ld_s8((arg0 + 26 /*Sprite.hidden*/))));
                        (temp_t8_4 = (s8)(((s8)((((s32)(pp_ld_u8((arg0 + 24 /*Sprite.alpha*/)))) == 0)))));
                        if ((((s32)(temp_t8_4)) != ((s32)(var_v1_3))))
                            {
                                pp_st_s8((arg0 + 26 /*Sprite.hidden*/), temp_t8_4);
                                pp_call_v(0x80094EC8u, "i", "Input_ApplyPadConfig", 1, pp_ai((u32)(arg0)));
                                (var_v1_3 = (s8)(pp_ld_s8((arg0 + 26 /*Sprite.hidden*/))));
                            }
                        if ((((s32)(var_v1_3)) != 0))
                            {
                            }
                        else
                            {
                                pp_call_v(0x80094EC8u, "i", "Input_ApplyPadConfig", 1, pp_ai((u32)(arg0)));
                                goto block_46;
                            }
                    }
                else
                    {
                        pp_st_u8((arg0 + 24 /*Sprite.alpha*/), ((u8)(254)));
                        (sp60 = (s32)(var_t3));
                        pp_call_v(0x80094EC8u, "i", "Input_ApplyPadConfig", 1, pp_ai((u32)(arg0)));
block_46:
                        if ((sp28 != 0))
                            {
                            }
                        else
                            {
                                (temp_v0_4 = (s8)(pp_ld_s8(((0x8013C068u + (u32)(pp_ld_u8((sp2C + 1 /*PlayerInput.state*/))) * 10u) + (u32)(sp60) * 1u))));
                                (temp_v1_3 = (s32)((((s32)(temp_v0_4)) + 1)));
                                if ((sp64 != ((s32)(temp_v0_4))))
                                    {
                                        (sp64 = (s32)(((s32)(temp_v0_4))));
                                        pp_st_u32((arg0 + 44 /*Sprite.selector*/), (((pp_ld_u32((arg0 + 44 /*Sprite.selector*/)) & ((u32)(65535)))) | ((u32)(((((temp_v1_3 << 16)) & 16711680))))));
                                        if ((((sp64 == 25)) && ((((sp60 == 0)) || ((sp60 == 1))))))
                                            {
                                                (sp64 = (s32)(temp_v1_3));
                                            }
                                        (temp_a2_2 = (s16)(pp_ld_s16((arg0 + 22 /*Sprite.height*/))));
                                        pp_call_v(0x800FE5B0u, "iiii", "stat_race_update", 4, pp_ai((u32)(arg0)), pp_ai((u32)(pp_ld_s32((0x8011407Cu + (u32)(sp64) * 4u)))), pp_ai((u32)(((s32)(temp_a2_2)))), pp_ai((u32)(((s32)(temp_a2_2)))));
                                    }
                            }
                    }
            }
        return 1;
    }
}

PPRet pp_thunk_game_results_input(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_game_results_input((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_game_results_input = { "game_results_input", 0x800FF724u, "i", 'i', 32, pp_thunk_game_results_input, 'g' };
