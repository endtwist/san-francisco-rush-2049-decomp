/*
 * car_impact_feedback — starts and stops a car's impact and scrape sounds from its body forces.
 *
 * m is the car's audio model. For a crashed car it only resets the player's impact state (impact_state_reset). Otherwise it
 * records the four corner forces and the centre force of the model into the player's impact table (0x80140808 + 120 * player,
 * via impact_point_record), takes the strongest flagged force and scales it (0x80124328, clamped to about 150..235), ages out
 * the stored points, and starts sound commands (snd_start_cmd) for the hit, with a random pitch in 48..61. While the car is
 * faster than 20 and a corner has body force, a looping scrape sound is started and later freed (snd_free) after a delay;
 * a change of collision kind (1 to 4) plays one of three further sounds.
 *
 * ROM: 0x800DEF68 (2976 bytes)
 */
#include "pp_rt.h"

void pp_car_impact_feedback(u32 m);

void pp_car_impact_feedback(u32 m)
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
        temp_s6 = pp_ld_s16(m + 1990 /*AudioModel2056.player*/);
        var_a3 = 0;
        if (pp_ld_s8(m + 1600 /*AudioModel2056.crash*/) != 0)
            {
                pp_call_v(0x800D5BB0u, "i", "impact_state_reset", 1, pp_ai((u32)temp_s6));
                return;
            }
        temp_f22 = pp_ld_f32(0x80124324u);
        do
            {
                pp_call_v(0x800DED78u, "iiif", "impact_point_record", 4, pp_ai((u32)(s32)pp_ld_s16(m + 1990 /*AudioModel2056.player*/)), pp_ai((u32)var_a3), pp_ai(m + 196 /*AudioModel2056.body_force*/ + (u32)var_a3 * 12u), pp_af(temp_f22));
                var_a3 = (s16)(var_a3 + 1);
            }
        while (var_a3 < 4);
        pp_call_v(0x800DED78u, "iiif", "impact_point_record", 4, pp_ai((u32)(s32)pp_ld_s16(m + 1990 /*AudioModel2056.player*/)), pp_ai(4), pp_ai(m + 304 /*AudioModel2056.center_force*/), pp_af(temp_f22));
        temp_s2 = 0x80140BE0u + (u32)temp_s6 * 4u;
        temp_f0 = pp_ld_f32(temp_s2);
        var_s0 = 0;
        var_f12 = 0.0f;
        if (temp_f0 != 0.0f && (pp_ld_f32(0x8002EB90u) - temp_f0 > 1.0f || pp_ld_f32(0x8002EB90u) < temp_f0))
            {
                pp_st_f32(temp_s2, 0.0f);
            }
        temp_a2 = 0x80140808u + (u32)temp_s6 * 120u;
        var_v0 = temp_a2 + 0 /*Impact120.point*/ + 0 * 24u;
        var_v1 = 0;
        do
            {
                var_v1 = var_v1 + 24;
                if (pp_ld_s32(var_v0 + 20 /*Impact24.flag*/) != 0)
                    {
                        temp_f0_2 = pp_ld_f32(var_v0 + 0 /*Impact24.force*/);
                        if (var_f12 < temp_f0_2)
                            {
                                var_f12 = temp_f0_2;
                            }
                    }
                ({ u32 _o = var_v0; var_v0 += 24u; _o; });
            }
        while (var_v1 < 96);
        var_f2 = 1.5e2f;
        temp_f0_3 = var_f12 * pp_ld_f32(0x80124328u);
        if (temp_f0_3 < 1.5e2f)
            {
            }
        else
            if (temp_f0_3 > 235.0f)
                {
                    var_f2 = 235.0f;
                }
            else
                {
                    var_f2 = temp_f0_3;
                }
        temp_f22_2 = pp_ld_f32(0x8012432Cu);
        var_a0 = 0;
        var_v0_2 = temp_a2 + 0 /*Impact120.point*/ + 0 * 24u;
        var_f18 = (var_f2 * 0.00390625f) * temp_f22_2;
        do
            {
                if (pp_ld_s32(var_v0_2 + 20 /*Impact24.flag*/) != 0)
                    {
                        if (var_f12 * 0.5f < pp_ld_f32(var_v0_2 + 0 /*Impact24.force*/))
                            {
                                var_s0 = (s16)(var_s0 | (1 << var_a0));
                            }
                        pp_st_f32(var_v0_2 + 0 /*Impact24.force*/, 0.0f);
                        pp_st_s32(var_v0_2 + 20 /*Impact24.flag*/, 0);
                    }
                var_a0 = var_a0 + 1;
                ({ u32 _o = var_v0_2; var_v0_2 += 24u; _o; });
            }
        while (var_a0 < 4);
        if (var_s0 != 0)
            {
                if (pp_ld_f32(temp_s2) == 0.0f)
                    {
                        temp_t7 = (s32)((u32)pp_ld_s32(0x8011735Cu) * 1103515245u + 12345u);
                        pp_st_s32(0x8011735Cu, temp_t7);
                        pp_call_i(0x800D5C90u, "iiiifff", "snd_start_cmd", 7, pp_ai((u32)pp_f2i_s32(((f32)((temp_t7 >> 16) & 32767) * 13.0f) / 32768.0f + 48.0f)), pp_ai((u32)pp_ld_s16(m + 1990 /*AudioModel2056.player*/)), pp_ai(1u), pp_ai(1u), pp_af(var_f18), pp_af((f32)pp_ld_s16(0x8011F020u + (u32)var_s0 * 2u)), pp_af((f32)pp_ld_s16(0x8011F040u + (u32)var_s0 * 2u)));
                        pp_st_f32(temp_s2, pp_ld_f32(0x8002EB90u));
                    }
                else
                    {
                        temp_t8 = (s32)((u32)pp_ld_s32(0x8011735Cu) * 1103515245u + 12345u);
                        pp_st_s32(0x8011735Cu, temp_t8);
                        pp_call_i(0x800D5C90u, "iiiifff", "snd_start_cmd", 7, pp_ai((u32)pp_f2i_s32(((f32)((temp_t8 >> 16) & 32767) * 13.0f) / 32768.0f + 48.0f)), pp_ai((u32)pp_ld_s16(m + 1990 /*AudioModel2056.player*/)), pp_ai(1u), pp_ai(1u), pp_af(var_f18), pp_af((f32)pp_ld_s16(0x8011F020u + (u32)var_s0 * 2u)), pp_af((f32)pp_ld_s16(0x8011F040u + (u32)var_s0 * 2u)));
                        pp_st_f32(temp_s2, 0.0f);
                    }
            }
        else
            {
                temp_a1 = 0x80140808u + (u32)temp_s6 * 120u;
                var_s0 = 0;
                if (pp_ld_s32(temp_a1 + 0 /*Impact120.point*/ + 4 * 24u + 20 /*Impact24.flag*/) != 0)
                    {
                        var_f12_2 = 0.0f;
                        var_v0_3 = 0;
                        var_v1_2 = temp_a2 + 0 /*Impact120.point*/ + 4 * 24u + 4 /*Impact24.vector*/;
                        do
                            {
                                var_v0_3 = var_v0_3 + 4;
                                temp_f2 = fabsf(pp_ld_f32(var_v1_2));
                                if (var_f12_2 < temp_f2)
                                    {
                                        var_f12_2 = temp_f2;
                                    }
                                ({ u32 _o = var_v1_2; var_v1_2 += 4u; _o; });
                            }
                        while (var_v0_3 != 12);
                        var_f2_2 = 1.8e2f;
                        temp_f0_4 = var_f12_2 * pp_ld_f32(0x80124330u);
                        if (temp_f0_4 < 1.8e2f)
                            {
                            }
                        else
                            if (temp_f0_4 > 235.0f)
                                {
                                    var_f2_2 = 235.0f;
                                }
                            else
                                {
                                    var_f2_2 = temp_f0_4;
                                }
                        var_f18 = var_f2_2 * 0.00390625f;
                        temp_f2_2 = pp_ld_f32(temp_a1 + 0 /*Impact120.point*/ + 4 * 24u + 4 /*Impact24.vector*/ + 0 * 4u);
                        temp_f16 = var_f12_2 * 0.5f;
                        if (temp_f16 < fabsf(temp_f2_2))
                            {
                                var_s0 = 2;
                                if (temp_f2_2 < 0.0f)
                                    {
                                        var_s0 = 1;
                                    }
                            }
                        temp_f2_3 = pp_ld_f32(temp_a1 + 0 /*Impact120.point*/ + 4 * 24u + 4 /*Impact24.vector*/ + 1 * 4u);
                        if (temp_f16 < fabsf(temp_f2_3))
                            {
                                if (temp_f2_3 < 0.0f)
                                    {
                                        var_s0 = (s16)(var_s0 | 4);
                                    }
                                else
                                    {
                                        var_s0 = (s16)(var_s0 | 8);
                                    }
                            }
                        if (temp_f16 < fabsf(pp_ld_f32(temp_a1 + 0 /*Impact120.point*/ + 4 * 24u + 4 /*Impact24.vector*/ + 2 * 4u)))
                            {
                                var_s0 = (s16)(var_s0 | 1);
                            }
                        pp_st_f32(temp_a1 + 0 /*Impact120.point*/ + 4 * 24u + 0 /*Impact24.force*/, 0.0f);
                        pp_st_s32(temp_a1 + 0 /*Impact120.point*/ + 4 * 24u + 20 /*Impact24.flag*/, 0);
                    }
                if (var_s0 != 0)
                    {
                        temp_t9 = (s32)((u32)pp_ld_s32(0x8011735Cu) * 1103515245u + 12345u);
                        pp_st_s32(0x8011735Cu, temp_t9);
                        pp_call_i(0x800D5C90u, "iiiifff", "snd_start_cmd", 7, pp_ai((u32)pp_f2i_s32(((f32)((temp_t9 >> 16) & 32767) * 13.0f) / 32768.0f + 48.0f)), pp_ai((u32)pp_ld_s16(m + 1990 /*AudioModel2056.player*/)), pp_ai(1u), pp_ai(1u), pp_af(var_f18), pp_af((f32)pp_ld_s16(0x8011F020u + (u32)var_s0 * 2u)), pp_af((f32)pp_ld_s16(0x8011F040u + (u32)var_s0 * 2u)));
                    }
            }
        if (var_s0 == 0 && pp_ld_f32(m + 1008 /*AudioModel2056.speed*/) > 2.0e1f)
            {
                var_v0_4 = 0;
                if (pp_ld_f32(m + 196 /*AudioModel2056.body_force*/ + 0 * 12u + 0 * 4u) != 0.0f || pp_ld_f32(m + 196 /*AudioModel2056.body_force*/ + 2 * 12u + 0 * 4u) != 0.0f)
                    {
                        var_v0_4 = 1;
                    }
                if (pp_ld_f32(m + 196 /*AudioModel2056.body_force*/ + 1 * 12u + 0 * 4u) != 0.0f || pp_ld_f32(m + 196 /*AudioModel2056.body_force*/ + 3 * 12u + 0 * 4u) != 0.0f)
                    {
                        var_v0_4 = (s16)(var_v0_4 | 2);
                    }
                temp_s2_2 = 0x80140A08u + (u32)temp_s6 * 2u;
                temp_v1 = pp_ld_s16(temp_s2_2);
                var_s4 = 0;
                switch ((s32)temp_v1)
                    {
                        case 0:
                            pp_st_f32(0x80140B10u + (u32)temp_s6 * 4u, pp_ld_f32(0x8002EB90u));
                        pp_st_s16(temp_s2_2, var_v0_4);
                        var_s4 = var_v0_4;
                        break;
                        case 1:
                            case 2:
                                case 3:
                                    if (var_v0_4 == 0)
                                        {
                                            temp_s0 = 0x80140AE0u + (u32)temp_s6 * 4u;
                                            pp_call_v(0x80091C04u, "i", "snd_free", 1, pp_ai((u32)pp_ld_s32(temp_s0)));
                                            pp_st_s32(temp_s0, -1);
                                            pp_st_s16(temp_s2_2, 0);
block_68:
                                            pp_st_f32(0x80140B10u + (u32)temp_s6 * 4u, 0.0f);
                                        }
                                    else
                                        {
                                            temp_f0_5 = pp_ld_f32(0x80140B10u + (u32)temp_s6 * 4u);
                                            if (pp_ld_f32(0x80124350u) < pp_ld_f32(0x8002EB90u) - temp_f0_5 || pp_ld_f32(0x8002EB90u) < temp_f0_5)
                                                {
                                                    pp_st_s16(temp_s2_2, (s16)(temp_v1 + 3));
                                                    var_s4 = pp_ld_s16(temp_s2_2);
                                                }
                                        }
                        break;
                        case 4:
                            case 5:
                                case 6:
                                    if (var_v0_4 == 0)
                                        {
                                            temp_s0_2 = 0x80140AE0u + (u32)temp_s6 * 4u;
                                            pp_call_v(0x80091C04u, "i", "snd_free", 1, pp_ai((u32)pp_ld_s32(temp_s0_2)));
                                            pp_st_s32(temp_s0_2, -1);
                                            pp_st_s16(temp_s2_2, 0);
                                            goto block_68;
                                        }
                        break;
                    }
                switch ((s32)var_s4)
                    {
                        case 1:
                            temp_t7_2 = (s32)((u32)pp_ld_s32(0x8011735Cu) * 1103515245u + 12345u);
                        pp_st_s32(0x8011735Cu, temp_t7_2);
                        pp_call_i(0x800D5C90u, "iiiifff", "snd_start_cmd", 7, pp_ai((u32)pp_f2i_s32(((f32)((temp_t7_2 >> 16) & 32767) * 13.0f) / 32768.0f + 48.0f)), pp_ai((u32)pp_ld_s16(m + 1990 /*AudioModel2056.player*/)), pp_ai(1u), pp_ai(1u), pp_af(temp_f22_2), pp_af(1.0f), pp_af(0.0f));
                        break;
                        case 2:
                            temp_t6 = (s32)((u32)pp_ld_s32(0x8011735Cu) * 1103515245u + 12345u);
                        pp_st_s32(0x8011735Cu, temp_t6);
                        pp_call_i(0x800D5C90u, "iiiifff", "snd_start_cmd", 7, pp_ai((u32)pp_f2i_s32(((f32)((temp_t6 >> 16) & 32767) * 13.0f) / 32768.0f + 48.0f)), pp_ai((u32)pp_ld_s16(m + 1990 /*AudioModel2056.player*/)), pp_ai(1u), pp_ai(1u), pp_af(temp_f22_2), pp_af(-1.0f), pp_af(0.0f));
                        break;
                        case 3:
                            temp_t9_2 = (s32)((u32)pp_ld_s32(0x8011735Cu) * 1103515245u + 12345u);
                        pp_st_s32(0x8011735Cu, temp_t9_2);
                        pp_call_i(0x800D5C90u, "iiiifff", "snd_start_cmd", 7, pp_ai((u32)pp_f2i_s32(((f32)((temp_t9_2 >> 16) & 32767) * 13.0f) / 32768.0f + 48.0f)), pp_ai((u32)pp_ld_s16(m + 1990 /*AudioModel2056.player*/)), pp_ai(1u), pp_ai(1u), pp_af(temp_f22_2), pp_af(0.0f), pp_af(0.0f));
                        break;
                        case 4:
                            pp_st_s32(0x80140AE0u + (u32)temp_s6 * 4u, (s32)pp_call_i(0x800D5C90u, "iiiifff", "snd_start_cmd", 7, pp_ai(19u), pp_ai((u32)pp_ld_s16(m + 1990 /*AudioModel2056.player*/)), pp_ai(1u), pp_ai(2u), pp_af(temp_f22_2), pp_af(1.0f), pp_af(0.0f)));
                        break;
                        case 5:
                            pp_st_s32(0x80140AE0u + (u32)temp_s6 * 4u, (s32)pp_call_i(0x800D5C90u, "iiiifff", "snd_start_cmd", 7, pp_ai(19u), pp_ai((u32)pp_ld_s16(m + 1990 /*AudioModel2056.player*/)), pp_ai(1u), pp_ai(2u), pp_af(temp_f22_2), pp_af(-1.0f), pp_af(0.0f)));
                        break;
                        case 6:
                            pp_st_s32(0x80140AE0u + (u32)temp_s6 * 4u, (s32)pp_call_i(0x800D5C90u, "iiiifff", "snd_start_cmd", 7, pp_ai(19u), pp_ai((u32)pp_ld_s16(m + 1990 /*AudioModel2056.player*/)), pp_ai(1u), pp_ai(2u), pp_af(temp_f22_2), pp_af(0.0f), pp_af(0.0f)));
                        break;
                    }
            }
        else
            {
                temp_s0_3 = 0x80140AE0u + (u32)temp_s6 * 4u;
                pp_call_v(0x80091C04u, "i", "snd_free", 1, pp_ai((u32)pp_ld_s32(temp_s0_3)));
                pp_st_s32(temp_s0_3, -1);
                pp_st_s16(0x80140A08u + (u32)temp_s6 * 2u, 0);
                pp_st_f32(0x80140B10u + (u32)temp_s6 * 4u, 0.0f);
            }
        temp_a0 = 0x80142518u + (u32)temp_s6 * 4u;
        temp_f0_6 = pp_ld_f32(temp_a0);
        if (temp_f0_6 != 0.0f && (pp_ld_f32(0x8012436Cu) < pp_ld_f32(0x8002EB90u) - temp_f0_6 || pp_ld_f32(0x8002EB90u) < temp_f0_6))
            {
                pp_st_f32(temp_a0, 0.0f);
            }
        temp_v0 = pp_ld_s8(m + 1602 /*AudioModel2056.collision_kind*/);
        if (temp_v0 < pp_ld_s8(m + 1603 /*AudioModel2056.last_collision_kind*/))
            {
                pp_st_s8(m + 1603 /*AudioModel2056.last_collision_kind*/, temp_v0);
            }
        if (temp_v0 != pp_ld_s8(m + 1603 /*AudioModel2056.last_collision_kind*/) && (pp_st_s8(m + 1603 /*AudioModel2056.last_collision_kind*/, temp_v0), pp_ld_f32(temp_a0) == 0.0f) && (pp_st_f32(temp_a0, pp_ld_f32(0x8002EB90u)), !(pp_ld_s32(0x801174B4u) & 2097152)))
            {
                temp_v0_2 = pp_ld_s8(m + 1603 /*AudioModel2056.last_collision_kind*/);
                switch ((s32)temp_v0_2)
                    {
                        case 1:
                            temp_v0_3 = pp_ld_s16(m + 1604 /*AudioModel2056.collision_direction*/);
                        pp_call_i(0x800D5C90u, "iiiifff", "snd_start_cmd", 7, pp_ai(9u), pp_ai((u32)pp_ld_s16(m + 1990 /*AudioModel2056.player*/)), pp_ai(1u), pp_ai(2u), pp_af(1.0f), pp_af((f32)pp_ld_s16(0x8011F020u + (u32)temp_v0_3 * 2u)), pp_af((f32)pp_ld_s16(0x8011F040u + (u32)temp_v0_3 * 2u)));
                        return;
                        case 2:
                            temp_v0_4 = pp_ld_s16(m + 1604 /*AudioModel2056.collision_direction*/);
                        pp_call_i(0x800D5C90u, "iiiifff", "snd_start_cmd", 7, pp_ai(5u), pp_ai((u32)pp_ld_s16(m + 1990 /*AudioModel2056.player*/)), pp_ai(1u), pp_ai(2u), pp_af(1.0f), pp_af((f32)pp_ld_s16(0x8011F020u + (u32)temp_v0_4 * 2u)), pp_af((f32)pp_ld_s16(0x8011F040u + (u32)temp_v0_4 * 2u)));
                        return;
                        case 3:
                            temp_v0_5 = pp_ld_s16(m + 1604 /*AudioModel2056.collision_direction*/);
                        pp_call_i(0x800D5C90u, "iiiifff", "snd_start_cmd", 7, pp_ai(3u), pp_ai((u32)pp_ld_s16(m + 1990 /*AudioModel2056.player*/)), pp_ai(1u), pp_ai(2u), pp_af(1.0f), pp_af((f32)pp_ld_s16(0x8011F020u + (u32)temp_v0_5 * 2u)), pp_af((f32)pp_ld_s16(0x8011F040u + (u32)temp_v0_5 * 2u)));
                        break;
                    }
            }
    }
}

PPRet pp_thunk_car_impact_feedback(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_impact_feedback(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_car_impact_feedback = { "car_impact_feedback", 0x800DEF68u, "i", 'v', 32, pp_thunk_car_impact_feedback, 'g' };
