/*
 * camera_transform — per-frame update of the sound voices.
 *
 * Moves voice entries between the lists at 0x80146138 and 0x80146160 and the
 * activity lists (list_remove, list_insert_before), starts voices
 * (snd_voice_start), checks and releases them (sndFXCheck, sndFXKeyOff) and
 * pushes volume, panning, surround panning and doppler to the sound driver
 * (snd_fx_volume, snd_fx_panning, snd_fx_surround_pan, snd_fx_doppler), after
 * audio_timing_sync.
 *
 * ROM: 0x80097CA0 (2228 bytes)
 */
#include "pp_rt.h"

void pp_camera_transform(void);

/* camera_transform @ 0x80097CA0 */
void pp_camera_transform(void)
{
    {
        f32 temp_f0;
        f32 temp_f0_2;
        f32 temp_f0_3;
        f32 temp_f0_4;
        f32 temp_f10;
        f32 temp_f2;
        f32 temp_f4;
        f32 temp_f6;
        f32 var_f2;
        u32 temp_s2;
        u32 temp_s2_2;
        u32 var_s1_2;
        u32 var_s1_3;
        u32 var_s1_4;
        u32 var_v0;
        s32 temp_a0_2;
        s32 temp_a0_3;
        s32 temp_a0_4;
        s32 temp_a1;
        s32 temp_a2;
        s32 temp_t6;
        s32 temp_v0;
        s32 temp_v0_2;
        s32 var_a1;
        s32 var_a1_2;
        s32 var_a1_3;
        s32 var_a1_4;
        s32 var_s0;
        s32 var_s0_2;
        s32 var_s1;
        s32 var_s4;
        s32 var_s4_2;
        s32 var_v0_2;
        s32 var_v0_3;
        s32 var_v0_4;
        s32 var_v0_5;
        s32 var_v0_6;
        u8 temp_v0_3;
        u32 temp_a0;
        u32 temp_a0_5;
        u32 temp_v1;
        u32 temp_v1_2;
        u32 temp_v1_3;
        if (pp_ld_s8(0x80110284u) != 0)
            {
                pp_st_s32(0x80144DB8u, pp_ld_s32(0x80144DB8u) + pp_ld_s32(0x801460D8u));
                var_v0 = 0x801460D8u;
                do
                    {
                        temp_t6 = pp_ld_s32(var_v0 + (u32)-4 * 1u);
                        var_v0 = var_v0 - 1 * 4u;
                        pp_st_s32(var_v0 + 1 * 4u, temp_t6);
                    }
                while (var_v0 >= 0x801460CCu);
                pp_st_s32(0x801460C8u, 0);
                if (pp_ld_s32(0x8011028Cu) != 0)
                    {
                        temp_v0 = pp_ld_s32(0x801460F4u);
                        var_s4 = 0;
                        var_s1 = 0;
                        var_s0 = 0;
                        if (temp_v0 > 0)
                            {
loop_5:
                                temp_v1 = (u32)(pp_ld_s32(0x80144C48u) + var_s0);
                                if (pp_ld_s8(temp_v1 + 0 * 1u) != 0 && pp_ld_s8(temp_v1 + 4 * 1u) != 0 && pp_ld_s8(temp_v1 + 2 * 1u) == 0)
                                    {
                                        var_s1 = var_s1 + 1;
                                        if (var_s1 != pp_div_s32(temp_v0, 4))
                                            {
                                                pp_call_v(0x80095924u, "i", "audio_timing_sync", 1, pp_ai((u32)pp_ld_s32(temp_v1 + 8 * 1u)));
                                                goto block_10;
                                            }
                                    }
                                else
                                    {
block_10:
                                        var_s4 = var_s4 + 1;
                                        var_s0 = var_s0 + 24;
                                        if (var_s4 < temp_v0)
                                            {
                                                goto loop_5;
                                            }
                                    }
                            }
                        if (var_s4 == temp_v0)
                            {
                                pp_st_s32(0x8011028Cu, 0);
                            }
                    }
                var_s4_2 = 0;
                var_s0_2 = 0;
                if (pp_ld_s32(0x801460F4u) > 0)
                    {
                        do
                            {
                                temp_v1_2 = (u32)(pp_ld_s32(0x80144C48u) + var_s0_2);
                                if (pp_ld_s8(temp_v1_2 + 0 * 1u) != 0 && pp_ld_s8(temp_v1_2 + 1 * 1u) != 0 && (s32)pp_call_i(0x800201D0u, "i", "sndFXCheck", 1, pp_ai((u32)pp_ld_s32((u32)(var_s0_2 + pp_ld_s32(0x80144C48u)) + 16 * 1u))) == -1)
                                    {
                                        var_s1_2 = pp_ld_u32(0x80146160u + 12 * 1u);
                                        temp_v0_2 = pp_ld_s32(0x80144C48u);
                                        if (var_s1_2 != 0)
                                            {
                                                do
                                                    {
                                                        temp_s2 = pp_ld_u32(var_s1_2 + 4 * 1u);
                                                        if (temp_v0_2 + var_s0_2 == pp_ld_s32(var_s1_2 + 12 * 1u))
                                                            {
                                                                pp_call_v(0x8009211Cu, "ii", "list_remove", 2, pp_ai(0x80146160u), pp_ai(var_s1_2));
                                                                pp_call_v(0x80091FBCu, "iii", "list_insert_before", 3, pp_ai(0x80146138u), pp_ai(var_s1_2), pp_ai(pp_ld_u32(0x80146138u + 8 * 1u)));
                                                            }
                                                        var_s1_2 = temp_s2;
                                                    }
                                                while (temp_s2 != 0);
                                            }
                                        temp_v1_3 = (u32)(var_s0_2 + temp_v0_2);
                                        pp_st_s32(0x801460C8u, pp_ld_s32(0x801460C8u) + 1);
                                        pp_st_s32(temp_v1_3 + 8 * 1u, 0);
                                        pp_st_s8(temp_v1_3 + 0 * 1u, 0);
                                    }
                                var_s4_2 = var_s4_2 + 1;
                                var_s0_2 = var_s0_2 + 24;
                            }
                        while (var_s4_2 < pp_ld_s32(0x801460F4u));
                    }
                var_s1_3 = pp_ld_u32(0x80146160u + 12 * 1u);
                if (var_s1_3 != 0)
                    {
                        do
                            {
                                temp_a0 = pp_ld_u32(var_s1_3 + 12 * 1u);
                                temp_s2_2 = pp_ld_u32(var_s1_3 + 4 * 1u);
                                if (temp_a0 != 0 && pp_ld_s8(temp_a0 + 2 * 1u) != 0 && pp_ld_u8(var_s1_3 + 8 * 1u) != 2)
                                    {
                                        pp_call_v(0x8009211Cu, "ii", "list_remove", 2, pp_ai(0x80146160u), pp_ai(var_s1_3));
                                        pp_call_v(0x80091FBCu, "iii", "list_insert_before", 3, pp_ai(0x80146138u), pp_ai(var_s1_3), pp_ai(pp_ld_u32(0x80146138u + 8 * 1u)));
                                    }
                                else
                                    if (temp_a0 == 0 || pp_ld_s8(temp_a0 + 5 * 1u) == 0)
                                        {
                                            temp_v0_3 = pp_ld_u8(var_s1_3 + 8 * 1u);
                                            switch ((s32)temp_v0_3)
                                                {
                                                    case 0:
                                                        if (pp_ld_s32(0x80144DB8u) > 0)
                                                            {
                                                                if ((s32)pp_call_i(0x80097AFCu, "iff", "snd_voice_start", 3, pp_ai(temp_a0), pp_af(pp_ld_f32(var_s1_3 + 16 * 1u)), pp_af(pp_ld_f32(var_s1_3 + 20 * 1u))) == 0)
                                                                    {
                                                                        goto block_109;
                                                                    }
                                                                pp_st_s32(0x80144DB8u, pp_ld_s32(0x80144DB8u) - 1);
                                                                default:
block_108:
                                                                    pp_call_v(0x8009211Cu, "ii", "list_remove", 2, pp_ai(0x80146160u), pp_ai(var_s1_3));
                                                                pp_call_v(0x80091FBCu, "iii", "list_insert_before", 3, pp_ai(0x80146138u), pp_ai(var_s1_3), pp_ai(pp_ld_u32(0x80146138u + 8 * 1u)));
                                                            }
                                                        else
                                                            {
block_109:
                                                                pp_st_u8(var_s1_3 + 9 * 1u, (u8)(pp_ld_u8(var_s1_3 + 9 * 1u) + 1));
                                                                if (pp_ld_u32(var_s1_3 + 12 * 1u) != 0)
                                                                    {
                                                                        pp_st_s8(pp_ld_u32(var_s1_3 + 12 * 1u) + 5 * 1u, 1);
                                                                    }
                                                                if (pp_ld_u8(var_s1_3 + 9 * 1u) >= 10 && pp_ld_u8(var_s1_3 + 8 * 1u) != 0)
                                                                    {
                                                                        pp_call_v(0x8009211Cu, "ii", "list_remove", 2, pp_ai(0x80146160u), pp_ai(var_s1_3));
                                                                        pp_call_v(0x80091FBCu, "iii", "list_insert_before", 3, pp_ai(0x80146138u), pp_ai(var_s1_3), pp_ai(pp_ld_u32(0x80146138u + 8 * 1u)));
                                                                    }
                                                            }
                                                    break;
                                                    case 2:
                                                        temp_a1 = pp_ld_s32(temp_a0 + 16 * 1u);
                                                    var_v0_2 = 1;
                                                    if (temp_a1 == -1)
                                                        {
                                                            pp_st_s8(temp_a0 + 0 * 1u, 0);
                                                            pp_st_s32(temp_a0 + 8 * 1u, 0);
                                                        }
                                                    else
                                                        if (pp_ld_s8(temp_a0 + 3 * 1u) == 0 && (s32)pp_call_i(0x8001FE58u, "ii", "sndFXKeyOff", 2, pp_ai((u32)temp_a1), pp_ai((u32)temp_a1)) != 0)
                                                            {
                                                                var_v0_2 = 0;
                                                            }
                                                        else
                                                            {
                                                                pp_st_s8(temp_a0 + 3 * 1u, 1);
                                                                if ((s32)pp_call_i(0x800201D0u, "i", "sndFXCheck", 1, pp_ai((u32)pp_ld_s32(temp_a0 + 16 * 1u))) != -1)
                                                                    {
                                                                        var_v0_2 = 0;
                                                                    }
                                                                else
                                                                    {
                                                                        pp_st_s8(temp_a0 + 0 * 1u, 0);
                                                                        pp_st_s32(temp_a0 + 8 * 1u, 0);
                                                                        var_v0_2 = 1;
                                                                    }
                                                            }
                                                    if (var_v0_2 == 0)
                                                        {
                                                            goto block_109;
                                                        }
                                                    pp_st_s32(0x801460C8u, pp_ld_s32(0x801460C8u) + 1);
                                                    goto block_108;
                                                    case 3:
                                                        temp_f0 = pp_ld_f32(var_s1_3 + 16 * 1u);
                                                    if (temp_f0 != -2.0f)
                                                        {
                                                            temp_a2 = pp_ld_s32(temp_a0 + 16 * 1u);
                                                            if (temp_a2 == -1)
                                                                {
                                                                    goto block_62;
                                                                }
                                                            temp_f6 = temp_f0 * 127.0f;
                                                            if (0 & 120)
                                                                {
                                                                    if (!(0 & 120))
                                                                        {
                                                                            var_a1 = (s32)((u32)pp_f2i_s32(temp_f6 - 2.1474836e9f) | 2147483648u);
                                                                        }
                                                                    else
                                                                        {
                                                                            goto block_58;
                                                                        }
                                                                }
                                                            else
                                                                {
                                                                    var_a1 = pp_f2i_s32(temp_f6);
                                                                    if (var_a1 < 0)
                                                                        {
block_58:
                                                                            var_a1 = -1;
                                                                        }
                                                                }
                                                            if ((s32)pp_call_i(0x8001FEA4u, "iii", "snd_fx_volume", 3, pp_ai((u32)temp_a2), pp_ai((u32)(var_a1 & 255)), pp_ai((u32)temp_a2)) != 0)
                                                                {
                                                                    var_v0_3 = 0;
                                                                }
                                                            else
                                                                {
block_62:
                                                                    var_v0_3 = 1;
                                                                }
                                                            if (var_v0_3 == 0)
                                                                {
                                                                    goto block_109;
                                                                }
                                                            goto block_65;
                                                        }
block_65:
                                                    temp_f0_2 = pp_ld_f32(var_s1_3 + 20 * 1u);
                                                    if (temp_f0_2 != -2.0f)
                                                        {
                                                            temp_a0_2 = pp_ld_s32(pp_ld_u32(var_s1_3 + 12 * 1u) + 16 * 1u);
                                                            if (temp_a0_2 == -1)
                                                                {
                                                                    goto block_75;
                                                                }
                                                            temp_f4 = ((temp_f0_2 + 1.0f) * 0.5f) * 127.0f;
                                                            if (0 & 120)
                                                                {
                                                                    if (!(0 & 120))
                                                                        {
                                                                            var_a1_2 = (s32)((u32)pp_f2i_s32(temp_f4 - 2.1474836e9f) | 2147483648u);
                                                                        }
                                                                    else
                                                                        {
                                                                            goto block_71;
                                                                        }
                                                                }
                                                            else
                                                                {
                                                                    var_a1_2 = pp_f2i_s32(temp_f4);
                                                                    if (var_a1_2 < 0)
                                                                        {
block_71:
                                                                            var_a1_2 = -1;
                                                                        }
                                                                }
                                                            if ((s32)pp_call_i(0x8001FFF4u, "ii", "snd_fx_panning", 2, pp_ai((u32)temp_a0_2), pp_ai((u32)(var_a1_2 & 255))) != 0)
                                                                {
                                                                    var_v0_4 = 0;
                                                                }
                                                            else
                                                                {
block_75:
                                                                    var_v0_4 = 1;
                                                                }
                                                            if (var_v0_4 == 0)
                                                                {
                                                                    goto block_109;
                                                                }
                                                            goto block_78;
                                                        }
block_78:
                                                    temp_f0_3 = pp_ld_f32(var_s1_3 + 24 * 1u);
                                                    if (temp_f0_3 != -2.0f)
                                                        {
                                                            temp_a0_3 = pp_ld_s32(pp_ld_u32(var_s1_3 + 12 * 1u) + 16 * 1u);
                                                            if (temp_a0_3 == -1)
                                                                {
                                                                    goto block_88;
                                                                }
                                                            temp_f10 = ((temp_f0_3 + 1.0f) * 0.5f) * 127.0f;
                                                            if (0 & 120)
                                                                {
                                                                    if (!(0 & 120))
                                                                        {
                                                                            var_a1_3 = (s32)((u32)pp_f2i_s32(temp_f10 - 2.1474836e9f) | 2147483648u);
                                                                        }
                                                                    else
                                                                        {
                                                                            goto block_84;
                                                                        }
                                                                }
                                                            else
                                                                {
                                                                    var_a1_3 = pp_f2i_s32(temp_f10);
                                                                    if (var_a1_3 < 0)
                                                                        {
block_84:
                                                                            var_a1_3 = -1;
                                                                        }
                                                                }
                                                            if ((s32)pp_call_i(0x8001FF4Cu, "ii", "snd_fx_surround_pan", 2, pp_ai((u32)temp_a0_3), pp_ai((u32)(var_a1_3 & 255))) != 0)
                                                                {
                                                                    var_v0_5 = 0;
                                                                }
                                                            else
                                                                {
block_88:
                                                                    var_v0_5 = 1;
                                                                }
                                                            if (var_v0_5 == 0)
                                                                {
                                                                    goto block_109;
                                                                }
                                                            goto block_91;
                                                        }
block_91:
                                                    temp_f2 = pp_ld_f32(var_s1_3 + 28 * 1u);
                                                    if (temp_f2 != -2.0f)
                                                        {
                                                            temp_a0_4 = pp_ld_s32(pp_ld_u32(var_s1_3 + 12 * 1u) + 16 * 1u);
                                                            if (temp_a0_4 == -1)
                                                                {
                                                                    goto block_104;
                                                                }
                                                            temp_f0_4 = temp_f2 * 8192.0f - 1.0f;
                                                            if (temp_f0_4 < 0.0f)
                                                                {
                                                                    var_f2 = 0.0f;
                                                                }
                                                            else
                                                                {
                                                                    var_f2 = temp_f0_4;
                                                                }
                                                            if (0 & 120)
                                                                {
                                                                    if (!(0 & 120))
                                                                        {
                                                                            var_a1_4 = (s32)((u32)pp_f2i_s32(var_f2 - 2.1474836e9f) | 2147483648u);
                                                                        }
                                                                    else
                                                                        {
                                                                            goto block_100;
                                                                        }
                                                                }
                                                            else
                                                                {
                                                                    var_a1_4 = pp_f2i_s32(var_f2);
                                                                    if (var_a1_4 < 0)
                                                                        {
block_100:
                                                                            var_a1_4 = -1;
                                                                        }
                                                                }
                                                            if ((s32)pp_call_i(0x8001FFA0u, "ii", "snd_fx_doppler", 2, pp_ai((u32)temp_a0_4), pp_ai((u32)(var_a1_4 & 65535))) != 0)
                                                                {
                                                                    var_v0_6 = 0;
                                                                }
                                                            else
                                                                {
block_104:
                                                                    var_v0_6 = 1;
                                                                }
                                                            if (var_v0_6 == 0)
                                                                {
                                                                    goto block_109;
                                                                }
                                                            goto block_108;
                                                        }
                                                    goto block_108;
                                                    case 4:
                                                        (s32)pp_call_i(0x80020518u, "i", "snd_set_mono", 1, pp_ai((u32)(pp_f2i_s32(pp_ld_f32(var_s1_3 + 16 * 1u)) & 255)));
                                                    goto block_108;
                                                }
                                        }
                                var_s1_3 = temp_s2_2;
                            }
                        while (temp_s2_2 != 0);
                    }
                var_s1_4 = pp_ld_u32(0x80146160u + 12 * 1u);
                if (var_s1_4 != 0)
                    {
                        do
                            {
                                temp_a0_5 = pp_ld_u32(var_s1_4 + 12 * 1u);
                                if (temp_a0_5 != 0)
                                    {
                                        pp_st_s8(temp_a0_5 + 5 * 1u, 0);
                                    }
                                var_s1_4 = pp_ld_u32(var_s1_4 + 4 * 1u);
                            }
                        while (var_s1_4 != 0);
                    }
            }
    }
}

PPRet pp_thunk_camera_transform(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_camera_transform();
    return r;
}
const PPPortInfo pp_info_camera_transform = { "camera_transform", 0x80097CA0u, "", 'v', 32, pp_thunk_camera_transform, 'g' };
