/* wave-2 ui (docs/040 A.2/B.4 behavioural identity; gamecore/wave2/ui/STATUS.md)
 *   function : mode_select_handler
 *   ROM addr : 0x800DEF68   size: 2976 bytes   image: game
 *   source   : SFRush2049-decomp/cloud/work/module_campaign_20261002/ai/model_audio/ROOT_DEF68/mode_select_handler.c : mode_select_handler (attempt, slice)
 *   oracle   : PASS 25/25 differentials on gamecore/wave2/ui/test/cases.txt
 * Written by tools/port2/ui/choose.py from a tools/port/port.py transform (or a
 * hand override in gamecore/wave2/ui/overrides/). Do not edit: fix the override. */
#include "pp_rt.h"

void pp_mode_select_handler(u32 m);

/* mode_select_handler @ 0x800DEF68: mechanically ported by port.py */
void pp_mode_select_handler(u32 m)
{
    {
        u32 temp_a1;
        u32 temp_a2;
        u32 var_v0;
        u32 var_v0_2;
        u32 var_v1_2;
        u32 temp_a0;
        u32 temp_s2;
        f32 temp_f0;
        f32 temp_f0_2;
        f32 temp_f0_3;
        f32 temp_f0_4;
        f32 temp_f0_5;
        f32 temp_f0_6;
        f32 temp_f16;
        f32 temp_f22;
        f32 temp_f22_2;
        f32 temp_f2;
        f32 temp_f2_2;
        f32 temp_f2_3;
        f32 var_f12;
        f32 var_f12_2;
        f32 var_f18;
        f32 var_f2;
        f32 var_f2_2;
        u32 temp_s2_2;
        s16 temp_s6;
        s16 temp_v0_3;
        s16 temp_v0_4;
        s16 temp_v0_5;
        s16 temp_v1;
        s16 var_a3;
        s16 var_s0;
        s16 var_s4;
        s16 var_v0_4;
        u32 temp_s0;
        u32 temp_s0_2;
        u32 temp_s0_3;
        s32 temp_t6;
        s32 temp_t7;
        s32 temp_t7_2;
        s32 temp_t8;
        s32 temp_t9;
        s32 temp_t9_2;
        s32 var_a0;
        s32 var_v0_3;
        s32 var_v1;
        s8 temp_v0;
        s8 temp_v0_2;
        (temp_s6 = (s16)(pp_ld_s16((m + 1990 /*AudioModel2056.player*/))));
        (var_a3 = (s16)(((s16)(0))));
        if ((((s32)(pp_ld_s8((m + 1600 /*AudioModel2056.crash*/)))) != 0))
            {
                pp_call_v(0x800D5BB0u, "i", "best_times_display", 1, pp_ai((u32)(temp_s6)));
                return;
            }
        (temp_f22 = (f32)(pp_ld_f32(0x80124324u)));
        do
            {
                pp_call_v(0x800DED78u, "iiif", "func_800DED78", 4, pp_ai((u32)(((s32)(pp_ld_s16((m + 1990 /*AudioModel2056.player*/)))))), pp_ai((u32)(var_a3)), pp_ai((u32)(((u32)(((m + 196 /*AudioModel2056.body_force*/) + (u32)(var_a3) * 12u))))), pp_af(temp_f22));
                (var_a3 = (s16)((s32)var_a3 + (s32)(1)));
            }
        while ((((s32)(var_a3)) < 4));
        pp_call_v(0x800DED78u, "iiif", "func_800DED78", 4, pp_ai((u32)(((s32)(pp_ld_s16((m + 1990 /*AudioModel2056.player*/)))))), pp_ai((u32)(((s16)(4)))), pp_ai((u32)(((u32)((m + 304 /*AudioModel2056.center_force*/))))), pp_af(temp_f22));
        (temp_s2 = (u32)((0x80140BE0u + (u32)(temp_s6) * 4u)));
        (temp_f0 = (f32)(pp_ld_f32(temp_s2)));
        (var_s0 = (s16)(((s16)(0))));
        (var_f12 = (f32)(0x0.0p+0f));
        if ((((temp_f0 != 0x0.0p+0f)) && ((((((pp_ld_f32(0x8002EB90u) - temp_f0)) > 0x1.0000000000000p+0f)) || ((pp_ld_f32(0x8002EB90u) < temp_f0))))))
            {
                pp_st_f32(temp_s2, 0x0.0p+0f);
            }
        (temp_a2 = (u32)((0x80140808u + (u32)(temp_s6) * 120u)));
        (var_v0 = (u32)(((temp_a2 + 0 /*Impact120.point*/) + (u32)(0) * 24u)));
        (var_v1 = (s32)(0));
        do
            {
                (var_v1 = (s32)((s32)var_v1 + (s32)(24)));
                if ((pp_ld_s32((var_v0 + 20 /*Impact24.flag*/)) != 0))
                    {
                        (temp_f0_2 = (f32)(pp_ld_f32((var_v0 + 0 /*Impact24.force*/))));
                        if ((var_f12 < temp_f0_2))
                            {
                                (var_f12 = (f32)(temp_f0_2));
                            }
                    }
                ({ u32 _o = var_v0; var_v0 += 24u; _o; });
            }
        while ((var_v1 < 96));
        (var_f2 = (f32)(0x1.2c00000000000p+7f));
        (temp_f0_3 = (f32)((var_f12 * pp_ld_f32(0x80124328u))));
        if ((temp_f0_3 < 0x1.2c00000000000p+7f))
            {
            }
        else
            if ((temp_f0_3 > 0x1.d600000000000p+7f))
                {
                    (var_f2 = (f32)(0x1.d600000000000p+7f));
                }
            else
                {
                    (var_f2 = (f32)(temp_f0_3));
                }
        (temp_f22_2 = (f32)(pp_ld_f32(0x8012432Cu)));
        (var_a0 = (s32)(0));
        (var_v0_2 = (u32)(((temp_a2 + 0 /*Impact120.point*/) + (u32)(0) * 24u)));
        (var_f18 = (f32)(((var_f2 * 0x1.0000000000000p-8f) * temp_f22_2)));
        do
            {
                if ((pp_ld_s32((var_v0_2 + 20 /*Impact24.flag*/)) != 0))
                    {
                        if ((((var_f12 * 0x1.0000000000000p-1f)) < pp_ld_f32((var_v0_2 + 0 /*Impact24.force*/))))
                            {
                                (var_s0 = (s16)((s32)var_s0 | (s32)((1 << var_a0))));
                            }
                        pp_st_f32((var_v0_2 + 0 /*Impact24.force*/), 0x0.0p+0f);
                        pp_st_s32((var_v0_2 + 20 /*Impact24.flag*/), 0);
                    }
                (var_a0 = (s32)((s32)var_a0 + (s32)(1)));
                ({ u32 _o = var_v0_2; var_v0_2 += 24u; _o; });
            }
        while ((var_a0 < 4));
        if ((((s32)(var_s0)) != 0))
            {
                if ((pp_ld_f32(temp_s2) == 0x0.0p+0f))
                    {
                        (temp_t7 = (s32)(((s32)(((((((u32)(pp_ld_s32(0x8011735Cu))) * 1103515245u)) + 12345u))))));
                        pp_st_s32(0x8011735Cu, temp_t7);
                        pp_call_i(0x800D5C90u, "iiiifff", "high_scores_display", 7, pp_ai((u32)(((u32)(pp_f2i_s32(((((((((f32)(((((temp_t7 >> 16)) & 32767)))) * 0x1.a000000000000p+3f)) / 0x1.0000000000000p+15f)) + 0x1.8000000000000p+5f))))))), pp_ai((u32)(((u32)(pp_ld_s16((m + 1990 /*AudioModel2056.player*/)))))), pp_ai((u32)(1u)), pp_ai((u32)(((u8)(1u)))), pp_af(var_f18), pp_af(((f32)(pp_ld_s16((0x8011F020u + (u32)(var_s0) * 2u))))), pp_af(((f32)(pp_ld_s16((0x8011F040u + (u32)(var_s0) * 2u))))));
                        pp_st_f32(temp_s2, pp_ld_f32(0x8002EB90u));
                    }
                else
                    {
                        (temp_t8 = (s32)(((s32)(((((((u32)(pp_ld_s32(0x8011735Cu))) * 1103515245u)) + 12345u))))));
                        pp_st_s32(0x8011735Cu, temp_t8);
                        pp_call_i(0x800D5C90u, "iiiifff", "high_scores_display", 7, pp_ai((u32)(((u32)(pp_f2i_s32(((((((((f32)(((((temp_t8 >> 16)) & 32767)))) * 0x1.a000000000000p+3f)) / 0x1.0000000000000p+15f)) + 0x1.8000000000000p+5f))))))), pp_ai((u32)(((u32)(pp_ld_s16((m + 1990 /*AudioModel2056.player*/)))))), pp_ai((u32)(1u)), pp_ai((u32)(((u8)(1u)))), pp_af(var_f18), pp_af(((f32)(pp_ld_s16((0x8011F020u + (u32)(var_s0) * 2u))))), pp_af(((f32)(pp_ld_s16((0x8011F040u + (u32)(var_s0) * 2u))))));
                        pp_st_f32(temp_s2, 0x0.0p+0f);
                    }
            }
        else
            {
                (temp_a1 = (u32)((0x80140808u + (u32)(temp_s6) * 120u)));
                (var_s0 = (s16)(((s16)(0))));
                if ((pp_ld_s32((((temp_a1 + 0 /*Impact120.point*/) + (u32)(4) * 24u) + 20 /*Impact24.flag*/)) != 0))
                    {
                        (var_f12_2 = (f32)(0x0.0p+0f));
                        (var_v0_3 = (s32)(0));
                        (var_v1_2 = (u32)((((temp_a2 + 0 /*Impact120.point*/) + (u32)(4) * 24u) + 4 /*Impact24.vector*/)));
                        do
                            {
                                (var_v0_3 = (s32)((s32)var_v0_3 + (s32)(4)));
                                (temp_f2 = (f32)(fabsf(pp_ld_f32(var_v1_2))));
                                if ((var_f12_2 < temp_f2))
                                    {
                                        (var_f12_2 = (f32)(temp_f2));
                                    }
                                ({ u32 _o = var_v1_2; var_v1_2 += 4u; _o; });
                            }
                        while ((var_v0_3 != 12));
                        (var_f2_2 = (f32)(0x1.6800000000000p+7f));
                        (temp_f0_4 = (f32)((var_f12_2 * pp_ld_f32(0x80124330u))));
                        if ((temp_f0_4 < 0x1.6800000000000p+7f))
                            {
                            }
                        else
                            if ((temp_f0_4 > 0x1.d600000000000p+7f))
                                {
                                    (var_f2_2 = (f32)(0x1.d600000000000p+7f));
                                }
                            else
                                {
                                    (var_f2_2 = (f32)(temp_f0_4));
                                }
                        (var_f18 = (f32)((var_f2_2 * 0x1.0000000000000p-8f)));
                        (temp_f2_2 = (f32)(pp_ld_f32(((((temp_a1 + 0 /*Impact120.point*/) + (u32)(4) * 24u) + 4 /*Impact24.vector*/) + (u32)(0) * 4u))));
                        (temp_f16 = (f32)((var_f12_2 * 0x1.0000000000000p-1f)));
                        if ((temp_f16 < fabsf(temp_f2_2)))
                            {
                                (var_s0 = (s16)(((s16)(2))));
                                if ((temp_f2_2 < 0x0.0p+0f))
                                    {
                                        (var_s0 = (s16)(((s16)(1))));
                                    }
                            }
                        (temp_f2_3 = (f32)(pp_ld_f32(((((temp_a1 + 0 /*Impact120.point*/) + (u32)(4) * 24u) + 4 /*Impact24.vector*/) + (u32)(1) * 4u))));
                        if ((temp_f16 < fabsf(temp_f2_3)))
                            {
                                if ((temp_f2_3 < 0x0.0p+0f))
                                    {
                                        (var_s0 = (s16)((s32)var_s0 | (s32)(4)));
                                    }
                                else
                                    {
                                        (var_s0 = (s16)((s32)var_s0 | (s32)(8)));
                                    }
                            }
                        if ((temp_f16 < fabsf(pp_ld_f32(((((temp_a1 + 0 /*Impact120.point*/) + (u32)(4) * 24u) + 4 /*Impact24.vector*/) + (u32)(2) * 4u)))))
                            {
                                (var_s0 = (s16)((s32)var_s0 | (s32)(1)));
                            }
                        pp_st_f32((((temp_a1 + 0 /*Impact120.point*/) + (u32)(4) * 24u) + 0 /*Impact24.force*/), 0x0.0p+0f);
                        pp_st_s32((((temp_a1 + 0 /*Impact120.point*/) + (u32)(4) * 24u) + 20 /*Impact24.flag*/), 0);
                    }
                if ((((s32)(var_s0)) != 0))
                    {
                        (temp_t9 = (s32)(((s32)(((((((u32)(pp_ld_s32(0x8011735Cu))) * 1103515245u)) + 12345u))))));
                        pp_st_s32(0x8011735Cu, temp_t9);
                        pp_call_i(0x800D5C90u, "iiiifff", "high_scores_display", 7, pp_ai((u32)(((u32)(pp_f2i_s32(((((((((f32)(((((temp_t9 >> 16)) & 32767)))) * 0x1.a000000000000p+3f)) / 0x1.0000000000000p+15f)) + 0x1.8000000000000p+5f))))))), pp_ai((u32)(((u32)(pp_ld_s16((m + 1990 /*AudioModel2056.player*/)))))), pp_ai((u32)(1u)), pp_ai((u32)(((u8)(1u)))), pp_af(var_f18), pp_af(((f32)(pp_ld_s16((0x8011F020u + (u32)(var_s0) * 2u))))), pp_af(((f32)(pp_ld_s16((0x8011F040u + (u32)(var_s0) * 2u))))));
                    }
            }
        if ((((((s32)(var_s0)) == 0)) && ((pp_ld_f32((m + 1008 /*AudioModel2056.speed*/)) > 0x1.4000000000000p+4f))))
            {
                (var_v0_4 = (s16)(((s16)(0))));
                if ((((pp_ld_f32((((m + 196 /*AudioModel2056.body_force*/) + (u32)(0) * 12u) + (u32)(0) * 4u)) != 0x0.0p+0f)) || ((pp_ld_f32((((m + 196 /*AudioModel2056.body_force*/) + (u32)(2) * 12u) + (u32)(0) * 4u)) != 0x0.0p+0f))))
                    {
                        (var_v0_4 = (s16)(((s16)(1))));
                    }
                if ((((pp_ld_f32((((m + 196 /*AudioModel2056.body_force*/) + (u32)(1) * 12u) + (u32)(0) * 4u)) != 0x0.0p+0f)) || ((pp_ld_f32((((m + 196 /*AudioModel2056.body_force*/) + (u32)(3) * 12u) + (u32)(0) * 4u)) != 0x0.0p+0f))))
                    {
                        (var_v0_4 = (s16)((s32)var_v0_4 | (s32)(2)));
                    }
                (temp_s2_2 = (u32)((0x80140A08u + (u32)(temp_s6) * 2u)));
                (temp_v1 = (s16)(pp_ld_s16(temp_s2_2)));
                (var_s4 = (s16)(((s16)(0))));
                switch (((s32)(temp_v1)))
                    {
                        case 0:
                            pp_st_f32((0x80140B10u + (u32)(temp_s6) * 4u), pp_ld_f32(0x8002EB90u));
                        pp_st_s16(temp_s2_2, var_v0_4);
                        (var_s4 = (s16)(var_v0_4));
                        break;
                        case 1:
                            case 2:
                                case 3:
                                    if ((((s32)(var_v0_4)) == 0))
                                        {
                                            (temp_s0 = (u32)((0x80140AE0u + (u32)(temp_s6) * 4u)));
                                            pp_call_v(0x80091C04u, "i", "scheduler_recv", 1, pp_ai((u32)(pp_ld_s32(temp_s0))));
                                            pp_st_s32(temp_s0, (-1));
                                            pp_st_s16(temp_s2_2, ((s16)(0)));
block_68:
                                            pp_st_f32((0x80140B10u + (u32)(temp_s6) * 4u), 0x0.0p+0f);
                                        }
                                    else
                                        {
                                            (temp_f0_5 = (f32)(pp_ld_f32((0x80140B10u + (u32)(temp_s6) * 4u))));
                                            if ((((pp_ld_f32(0x80124350u) < ((pp_ld_f32(0x8002EB90u) - temp_f0_5)))) || ((pp_ld_f32(0x8002EB90u) < temp_f0_5))))
                                                {
                                                    pp_st_s16(temp_s2_2, ((s16)((((s32)(temp_v1)) + 3))));
                                                    (var_s4 = (s16)(pp_ld_s16(temp_s2_2)));
                                                }
                                        }
                        break;
                        case 4:
                            case 5:
                                case 6:
                                    if ((((s32)(var_v0_4)) == 0))
                                        {
                                            (temp_s0_2 = (u32)((0x80140AE0u + (u32)(temp_s6) * 4u)));
                                            pp_call_v(0x80091C04u, "i", "scheduler_recv", 1, pp_ai((u32)(pp_ld_s32(temp_s0_2))));
                                            pp_st_s32(temp_s0_2, (-1));
                                            pp_st_s16(temp_s2_2, ((s16)(0)));
                                            goto block_68;
                                        }
                        break;
                    }
                switch (((s32)(var_s4)))
                    {
                        case 1:
                            (temp_t7_2 = (s32)(((s32)(((((((u32)(pp_ld_s32(0x8011735Cu))) * 1103515245u)) + 12345u))))));
                        pp_st_s32(0x8011735Cu, temp_t7_2);
                        pp_call_i(0x800D5C90u, "iiiifff", "high_scores_display", 7, pp_ai((u32)(((u32)(pp_f2i_s32(((((((((f32)(((((temp_t7_2 >> 16)) & 32767)))) * 0x1.a000000000000p+3f)) / 0x1.0000000000000p+15f)) + 0x1.8000000000000p+5f))))))), pp_ai((u32)(((u32)(pp_ld_s16((m + 1990 /*AudioModel2056.player*/)))))), pp_ai((u32)(1u)), pp_ai((u32)(((u8)(1u)))), pp_af(temp_f22_2), pp_af(0x1.0000000000000p+0f), pp_af(0x0.0p+0f));
                        break;
                        case 2:
                            (temp_t6 = (s32)(((s32)(((((((u32)(pp_ld_s32(0x8011735Cu))) * 1103515245u)) + 12345u))))));
                        pp_st_s32(0x8011735Cu, temp_t6);
                        pp_call_i(0x800D5C90u, "iiiifff", "high_scores_display", 7, pp_ai((u32)(((u32)(pp_f2i_s32(((((((((f32)(((((temp_t6 >> 16)) & 32767)))) * 0x1.a000000000000p+3f)) / 0x1.0000000000000p+15f)) + 0x1.8000000000000p+5f))))))), pp_ai((u32)(((u32)(pp_ld_s16((m + 1990 /*AudioModel2056.player*/)))))), pp_ai((u32)(1u)), pp_ai((u32)(((u8)(1u)))), pp_af(temp_f22_2), pp_af((-0x1.0000000000000p+0f)), pp_af(0x0.0p+0f));
                        break;
                        case 3:
                            (temp_t9_2 = (s32)(((s32)(((((((u32)(pp_ld_s32(0x8011735Cu))) * 1103515245u)) + 12345u))))));
                        pp_st_s32(0x8011735Cu, temp_t9_2);
                        pp_call_i(0x800D5C90u, "iiiifff", "high_scores_display", 7, pp_ai((u32)(((u32)(pp_f2i_s32(((((((((f32)(((((temp_t9_2 >> 16)) & 32767)))) * 0x1.a000000000000p+3f)) / 0x1.0000000000000p+15f)) + 0x1.8000000000000p+5f))))))), pp_ai((u32)(((u32)(pp_ld_s16((m + 1990 /*AudioModel2056.player*/)))))), pp_ai((u32)(1u)), pp_ai((u32)(((u8)(1u)))), pp_af(temp_f22_2), pp_af(0x0.0p+0f), pp_af(0x0.0p+0f));
                        break;
                        case 4:
                            pp_st_s32((0x80140AE0u + (u32)(temp_s6) * 4u), ((s32)(pp_call_i(0x800D5C90u, "iiiifff", "high_scores_display", 7, pp_ai((u32)(19u)), pp_ai((u32)(((u32)(pp_ld_s16((m + 1990 /*AudioModel2056.player*/)))))), pp_ai((u32)(1u)), pp_ai((u32)(((u8)(2u)))), pp_af(temp_f22_2), pp_af(0x1.0000000000000p+0f), pp_af(0x0.0p+0f)))));
                        break;
                        case 5:
                            pp_st_s32((0x80140AE0u + (u32)(temp_s6) * 4u), ((s32)(pp_call_i(0x800D5C90u, "iiiifff", "high_scores_display", 7, pp_ai((u32)(19u)), pp_ai((u32)(((u32)(pp_ld_s16((m + 1990 /*AudioModel2056.player*/)))))), pp_ai((u32)(1u)), pp_ai((u32)(((u8)(2u)))), pp_af(temp_f22_2), pp_af((-0x1.0000000000000p+0f)), pp_af(0x0.0p+0f)))));
                        break;
                        case 6:
                            pp_st_s32((0x80140AE0u + (u32)(temp_s6) * 4u), ((s32)(pp_call_i(0x800D5C90u, "iiiifff", "high_scores_display", 7, pp_ai((u32)(19u)), pp_ai((u32)(((u32)(pp_ld_s16((m + 1990 /*AudioModel2056.player*/)))))), pp_ai((u32)(1u)), pp_ai((u32)(((u8)(2u)))), pp_af(temp_f22_2), pp_af(0x0.0p+0f), pp_af(0x0.0p+0f)))));
                        break;
                    }
            }
        else
            {
                (temp_s0_3 = (u32)((0x80140AE0u + (u32)(temp_s6) * 4u)));
                pp_call_v(0x80091C04u, "i", "scheduler_recv", 1, pp_ai((u32)(pp_ld_s32(temp_s0_3))));
                pp_st_s32(temp_s0_3, (-1));
                pp_st_s16((0x80140A08u + (u32)(temp_s6) * 2u), ((s16)(0)));
                pp_st_f32((0x80140B10u + (u32)(temp_s6) * 4u), 0x0.0p+0f);
            }
        (temp_a0 = (u32)((0x80142518u + (u32)(temp_s6) * 4u)));
        (temp_f0_6 = (f32)(pp_ld_f32(temp_a0)));
        if ((((temp_f0_6 != 0x0.0p+0f)) && ((((pp_ld_f32(0x8012436Cu) < ((pp_ld_f32(0x8002EB90u) - temp_f0_6)))) || ((pp_ld_f32(0x8002EB90u) < temp_f0_6))))))
            {
                pp_st_f32(temp_a0, 0x0.0p+0f);
            }
        (temp_v0 = (s8)(pp_ld_s8((m + 1602 /*AudioModel2056.collision_kind*/))));
        if ((((s32)(temp_v0)) < ((s32)(pp_ld_s8((m + 1603 /*AudioModel2056.last_collision_kind*/))))))
            {
                pp_st_s8((m + 1603 /*AudioModel2056.last_collision_kind*/), temp_v0);
            }
        if (((((((s32)(temp_v0)) != ((s32)(pp_ld_s8((m + 1603 /*AudioModel2056.last_collision_kind*/)))))) && ((pp_st_s8((m + 1603 /*AudioModel2056.last_collision_kind*/), temp_v0), ((pp_ld_f32(temp_a0) == 0x0.0p+0f))))) && ((pp_st_f32(temp_a0, pp_ld_f32(0x8002EB90u)), (!((pp_ld_s32(0x801174B4u) & 2097152)))))))
            {
                (temp_v0_2 = (s8)(pp_ld_s8((m + 1603 /*AudioModel2056.last_collision_kind*/))));
                switch (((s32)(temp_v0_2)))
                    {
                        case 1:
                            (temp_v0_3 = (s16)(pp_ld_s16((m + 1604 /*AudioModel2056.collision_direction*/))));
                        pp_call_i(0x800D5C90u, "iiiifff", "high_scores_display", 7, pp_ai((u32)(9u)), pp_ai((u32)(((u32)(pp_ld_s16((m + 1990 /*AudioModel2056.player*/)))))), pp_ai((u32)(1u)), pp_ai((u32)(((u8)(2u)))), pp_af(0x1.0000000000000p+0f), pp_af(((f32)(pp_ld_s16((0x8011F020u + (u32)(temp_v0_3) * 2u))))), pp_af(((f32)(pp_ld_s16((0x8011F040u + (u32)(temp_v0_3) * 2u))))));
                        return;
                        case 2:
                            (temp_v0_4 = (s16)(pp_ld_s16((m + 1604 /*AudioModel2056.collision_direction*/))));
                        pp_call_i(0x800D5C90u, "iiiifff", "high_scores_display", 7, pp_ai((u32)(5u)), pp_ai((u32)(((u32)(pp_ld_s16((m + 1990 /*AudioModel2056.player*/)))))), pp_ai((u32)(1u)), pp_ai((u32)(((u8)(2u)))), pp_af(0x1.0000000000000p+0f), pp_af(((f32)(pp_ld_s16((0x8011F020u + (u32)(temp_v0_4) * 2u))))), pp_af(((f32)(pp_ld_s16((0x8011F040u + (u32)(temp_v0_4) * 2u))))));
                        return;
                        case 3:
                            (temp_v0_5 = (s16)(pp_ld_s16((m + 1604 /*AudioModel2056.collision_direction*/))));
                        pp_call_i(0x800D5C90u, "iiiifff", "high_scores_display", 7, pp_ai((u32)(3u)), pp_ai((u32)(((u32)(pp_ld_s16((m + 1990 /*AudioModel2056.player*/)))))), pp_ai((u32)(1u)), pp_ai((u32)(((u8)(2u)))), pp_af(0x1.0000000000000p+0f), pp_af(((f32)(pp_ld_s16((0x8011F020u + (u32)(temp_v0_5) * 2u))))), pp_af(((f32)(pp_ld_s16((0x8011F040u + (u32)(temp_v0_5) * 2u))))));
                        break;
                    }
            }
    }
}

PPRet pp_thunk_mode_select_handler(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_mode_select_handler((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_mode_select_handler = { "mode_select_handler", 0x800DEF68u, "i", 'v', 32, pp_thunk_mode_select_handler, 'g' };
