/*
 * update_model — per-frame update of one car (index in s4).
 *
 * The game record at 0x80152818 (952 bytes per car) points at a human
 * player's control record through +896; null means the car is AI driven.
 * A car whose record state (+857) is 1 and that has stopped or is flagged
 * inactive is retired: the state becomes 2, its list entries are removed
 * (AI cars are shifted out of the list at 0x80152808) and the function
 * returns. Otherwise it runs crash_wreck_timer and
 * check_if_finished_resurrecting, resets sound and state through
 * car_sound_reset and race_car_reset, and scales the factor at +1816.
 * While the car is in a respawn flight (moving_state >= 0) it calls
 * update_resurrecting_car; otherwise, when the car is active, it runs sym
 * (preceded by ai_drive for AI cars) and for players derives a level from the
 * motion sums and stores it in the player's byte at 0x801440AD (772-byte
 * stride). Both paths end with race_car_snapshot. It then updates car sounds
 * (except for non-zero net nodes in mode 2), sets the appearance bits, and
 * makes the car collidable again after a grace period (5 seconds, or the
 * float at 0x80124480 in modes 5 and 6).
 *
 * ROM: 0x800E56F8 (1436 bytes)
 */
#include "pp_rt.h"

void pp_update_model(s32 ipa_s4);

void pp_update_model(s32 ipa_s4)
{
    {
        u32 temp_s2;
        f32 temp_f0;
        f32 var_f0;
        s32 temp_a0;
        s32 idx;
        u32 var_v0_2;
        s32 temp_a0_2;
        s32 temp_f6;
        s32 temp_lo;
        s32 temp_v0_2;
        s32 temp_v1;
        s32 var_a0;
        s8 temp_v0;
        s32 var_v1;
        u8 temp_v0_3;
        u32 temp_s0;
        u32 temp_s0_2;
        u32 temp_s3;
        temp_s2 = 0x80152818u + (u32)ipa_s4 * 952u;
        temp_s3 = pp_ld_u32(temp_s2 + 896 * 1u);
        if ((s8)pp_ld_u8(temp_s2 + 236 /*.pad0EC*/ + 621 * 1u) == 1 && ((temp_s0 = (u32)(ipa_s4 * 2056) * 1u + 0x8014A250u, pp_ld_f32(temp_s0 + 1008 * 1u) < 5.0f) || pp_ld_s16(temp_s0 + 1820 * 1u) == 0))
            {
                pp_st_u8(temp_s2 + 236 /*.pad0EC*/ + 621 * 1u, 2);
                pp_st_u8(temp_s2 + 236 /*.pad0EC*/ + 620 * 1u, 0);
                pp_st_s8(temp_s0 + 1600 * 1u, 0);
                pp_st_s16(temp_s0 + 1820 * 1u, 0);
                pp_st_f32(temp_s0 + 1008 * 1u, 0.0f);
                if (temp_s3 != 0)
                    {
                        if (pp_ld_s16(0x80153F08u) >= 7)
                            {
                                pp_st_s16(0x80153F08u, (s16)(pp_ld_s16(0x80153F08u) - 7));
                            }
                        pp_st_s8(0x801440ADu + (u32)(pp_ld_u8(temp_s3 + 1 * 1u) * 772) * 1u, 0);
                        return;
                    }
                idx = pp_ld_s16(0x80153F40u);
                var_a0 = pp_ld_s16(0x8015274Cu) - 1;
                for (; idx < var_a0; idx++)
                    {
                        pp_st_s16(0x80152808u + (u32)idx * 2u, pp_ld_s16(0x80152808u + (u32)(idx + 1) * 2u));
                    }
                pp_st_s16(0x8015274Cu, (s16)var_a0);
                pp_st_s16(0x80153F40u, (s16)(pp_ld_s16(0x80153F40u) - 1));
                pp_st_s16(0x80153F08u, (s16)(pp_ld_s16(0x80153F08u) - 1));
                return;
            }
        temp_s0_2 = (u32)(ipa_s4 * 2056) * 1u + 0x8014A250u;
        pp_call_v(0x800D138Cu, "i", "crash_wreck_timer", 1, pp_ai((u32)(s16)ipa_s4));
        pp_call_v(0x800D1248u, "i", "check_if_finished_resurrecting", 1, pp_ai(temp_s0_2));
        if ((s8)pp_ld_u8(temp_s2 + 236 /*.pad0EC*/ + 620 * 1u) == 2 && (s8)pp_ld_u8(temp_s2 + 236 /*.pad0EC*/ + 621 * 1u) <= 0)
            {
                pp_call_v(0x800D5828u, "i", "car_sound_reset", 1, pp_ai((u32)(s16)ipa_s4));
                pp_call_v(0x800E543Cu, "ii", "race_car_reset", 2, pp_ai(2), pp_ai((u32)(s16)ipa_s4));
            }
        else
            if (pp_ld_s8(temp_s0_2 + 1600 * 1u) != 0 && (s8)pp_ld_u8(temp_s2 + 236 /*.pad0EC*/ + 621 * 1u) >= 2)
                {
                    pp_st_s8(temp_s0_2 + 1600 * 1u, 0);
                }
        temp_f0 = (pp_ld_f32(temp_s0_2 + 1024 * 1u) * pp_ld_f32(temp_s0_2 + 2032 * 1u)) * ((f32)pp_ld_s16(temp_s0_2 + 1572 * 1u) * pp_ld_f32(0x8012447Cu) + 1.0f);
        pp_st_f32(temp_s0_2 + 2036 * 1u, temp_f0);
        pp_st_f32(temp_s0_2 + 1816 * 1u, pp_ld_f32(temp_s0_2 + 1816 * 1u) * temp_f0);
        if (pp_ld_s16(temp_s0_2 + 1732 * 1u) >= 0)
            {
                if (temp_s3 != 0)
                    {
                        pp_call_v(0x800D000Cu, "i", "update_resurrecting_car", 1, pp_ai(temp_s0_2));
                        if (pp_ld_s32(0x801174B4u) & 4194304)
                            {
                                pp_st_s8(0x801440ADu + (u32)(pp_ld_u8(temp_s3 + 1 * 1u) * 772) * 1u, 0);
                            }
                    }
                else
                    {
                        pp_call_v(0x800D000Cu, "i", "update_resurrecting_car", 1, pp_ai(temp_s0_2));
                    }
                pp_call_v(0x800D4D84u, "ii", "race_car_snapshot", 2, pp_ai((u32)ipa_s4), pp_ai((u32)pp_ld_s32(temp_s0_2 + 1812 * 1u)));
            }
        else
            if (pp_ld_s16(temp_s0_2 + 1820 * 1u) != 0)
                {
                    if (temp_s3 != 0)
                        {
                            pp_call_v(0x800E3724u, "i", "sym", 1, pp_ai(temp_s0_2));
                            if ((pp_ld_s32(0x801174B4u) & 4194304) && (pp_ld_s32(0x8014A110u) != 2 || (temp_v1 = pp_ld_s32(0x80152698u + (u32)pp_ld_s16(temp_s0_2 + 1990 * 1u) * 4u), temp_v1 == 0) || pp_ld_s8(pp_ld_u32(pp_ld_u32(pp_ld_u32((u32)temp_v1 + 0 * 1u) + 40 * 1u)) + 5 * 1u) < 0))
                                {
                                    temp_f6 = pp_f2i_s32((fabsf(pp_ld_f32(temp_s0_2 + 16 * 1u)) + fabsf(pp_ld_f32(temp_s0_2 + 20 * 1u))) + fabsf(pp_ld_f32(temp_s0_2 + 24 * 1u)));
                                    var_a0 = temp_f6;
                                    if (pp_ld_s32(0x8014A110u) == 6)
                                        {
                                            var_a0 = pp_div_s32(var_a0, 2);
                                            if ((s8)pp_ld_u8(temp_s2 + 236 /*.pad0EC*/ + 620 * 1u) == 1)
                                                {
                                                    var_a0 = var_a0 + 100000;
                                                }
                                            else
                                                {
                                                    temp_lo = pp_ld_s16(temp_s2 + 904 * 1u) * 100000;
                                                    pp_st_s16(temp_s2 + 904 * 1u, 0);
                                                    var_a0 = var_a0 + pp_div_s32(temp_lo, 800);
                                                }
                                        }
                                    var_v0_2 = 0x801163F8u;
                                    var_v1 = 0;
loop_34:
                                    if (var_a0 >= pp_ld_s32(var_v0_2))
                                        {
                                            var_v1 = var_v1 + 1;
                                            var_v0_2 = var_v0_2 + 1 * 4u;
                                            if (var_v1 < 36)
                                                {
                                                    goto loop_34;
                                                }
                                        }
                                    temp_v0 = pp_ld_s8(pp_ld_u32(pp_ld_u32(temp_s3 + 72 * 1u)) + 43 * 1u);
                                    if (temp_v0 == 0)
                                        {
                                            goto block_40;
                                        }
                                    if (temp_v0 == 1)
                                        {
                                            var_v1 = var_v1 - 4;
                                            if (var_v1 < 0)
                                                {
block_40:
                                                    var_v1 = 0;
                                                }
                                        }
                                    pp_st_s8(0x801440ADu + (u32)(pp_ld_u8(temp_s3 + 1 * 1u) * 772) * 1u, (s8)var_v1);
                                }
                        }
                    else
                        {
                            pp_call_v(0x800E4B58u, "i", "ai_drive", 1, pp_ai(temp_s0_2));
                            pp_call_v(0x800E3724u, "i", "sym", 1, pp_ai(temp_s0_2));
                        }
                    pp_call_v(0x800D4D84u, "ii", "race_car_snapshot", 2, pp_ai((u32)ipa_s4), pp_ai((u32)pp_ld_s32(temp_s0_2 + 1812 * 1u)));
                }
        if (pp_ld_s32(0x8014A110u) != 2 || pp_ld_s16(temp_s0_2 + 1990 * 1u) == 0)
            {
                pp_call_v(0x800E05F0u, "i", "car_sound_update", 1, pp_ai(temp_s0_2));
            }
        if (pp_ld_s8(temp_s0_2 + 1600 * 1u) != 0)
            {
                pp_st_s32(temp_s0_2 + 2004 * 1u, pp_ld_s32(temp_s0_2 + 2004 * 1u) | 112);
            }
        else
            {
                temp_v0_2 = pp_ld_s32(temp_s0_2 + 2004 * 1u);
                if (!(temp_v0_2 & 16))
                    {
                        pp_st_s32(temp_s0_2 + 2004 * 1u, temp_v0_2 & ~96);
                    }
            }
        if (pp_ld_s8(temp_s0_2 + 2027 * 1u) == 0)
            {
                if (pp_ld_s16(temp_s0_2 + 1732 * 1u) >= 0)
                    {
                        var_f0 = 0.0f;
                        pp_st_f32(temp_s2 + 780 * 1u, pp_ld_f32(temp_s0_2 + 1812 * 1u));
                    }
                else
                    {
                        var_f0 = pp_ld_f32(temp_s0_2 + 1812 * 1u) - pp_ld_f32(temp_s2 + 780 * 1u);
                    }
                if (((s8)pp_ld_u8(0x8013FECBu) != 0 || ((pp_ld_s32(0x8014A110u) != 6 || pp_ld_s32(0x8014A110u) != 5) && var_f0 >= 5.0f) || ((pp_ld_s32(0x8014A110u) == 6 || pp_ld_s32(0x8014A110u) == 5) && pp_ld_f32(0x80124480u) < var_f0)) && ((temp_v0_3 = pp_ld_u8(0x80153E8Fu + (u32)(pp_ld_s16(temp_s0_2 + 1990 * 1u) * 8) * 1u), temp_v0_3 == 0) || temp_v0_3 == 6))
                    {
                        pp_st_s8(temp_s0_2 + 2026 * 1u, 1);
                        pp_st_s8(temp_s0_2 + 2027 * 1u, 1);
                        pp_st_f32(temp_s2 + 780 * 1u, 0.0f);
                    }
            }
    }
}

PPRet pp_thunk_update_model(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_update_model((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_update_model = { "update_model", 0x800E56F8u, "i", 'v', 32, pp_thunk_update_model, 'g' };
