/*
 * hud_laptime_box_anim — blit callback of the lap-time box.
 *
 * Its player index is at +0x2C. Hidden when the index is beyond the player count (also clearing +0x28), when game state bit 8 is set, the clock is off
 * (0x8015723C), the player's lap counter (0x80142740 + 4 * index) is 0 or the player's car is finished; each change of the hide byte calls UpdateBlit.
 * When shown it sizes and places the box for the player.
 *
 * ROM: 0x80108154 (896 bytes)
 */
#include "pp_rt.h"

s32 pp_hud_laptime_box_anim(u32 arg0);

s32 pp_hud_laptime_box_anim(u32 arg0)
{
    {
        s32 sp8C;
        s32 sp88;
        s32 sp80;
        s8 sp7F;
        s32 sp5C;
        s32 sp44;
        s32 sp34;
        u32 sp30;
        u32 var_v1;
        f32 temp_f0;
        f32 temp_f4;
        s16 temp_v0;
        s32 temp_t6;
        s32 temp_t8_2;
        s32 temp_t9;
        s32 var_t8;
        s8 temp_t8;
        s8 var_v0;
        temp_t6 = pp_ld_s32(arg0 + 44 * 1u);
        sp80 = temp_t6;
        if (temp_t6 >= (s16)pp_ld_u16(0x80151AD0u))
            {
                pp_st_s32(arg0 + 40 * 1u, 0);
                if (pp_ld_s8(arg0 + 26 * 1u) != 1)
                    {
                        pp_st_s8(arg0 + 26 * 1u, 1);
                        pp_call_v(0x80094EC8u, "i", "UpdateBlit", 1, pp_ai(arg0));
                    }
            }
        else
            {
                var_v0 = (s8)((pp_ld_s32(0x801174B4u) & 8) != 0);
                if (var_v0 == 0)
                    {
                        temp_t8 = (s8)(pp_ld_s8(0x8015723Cu) == 0);
                        var_v0 = temp_t8;
                        if (temp_t8 == 0)
                            {
                                var_v0 = 0;
                                if ((f32)(s32)pp_ld_u8(0x80142740u + (u32)(sp80 * 4) * 1u) <= 0.0f)
                                    {
                                        var_v0 = 1;
                                    }
                                if (var_v0 == 0)
                                    {
                                        var_v0 = (s8)(pp_ld_u8(0x80152907u + (u32)(sp80 * 952) * 1u) == 1);
                                    }
                            }
                    }
                if (var_v0 != pp_ld_s8(arg0 + 26 * 1u))
                    {
                        pp_st_s8(arg0 + 26 * 1u, var_v0);
                        pp_call_v(0x80094EC8u, "i", "UpdateBlit", 1, pp_ai(arg0));
                    }
                if (pp_ld_s8(arg0 + 26 * 1u) != 0)
                    {
                    }
                else
                    {
                        temp_t9 = sp80 * 4;
                        sp30 = (u32)temp_t9 * 1u + 0x80142740u;
                        sp34 = temp_t9;
                        if ((s16)pp_ld_u16(0x80151AD0u) == 1)
                            {
                                (s32)pp_call_i(0x80007270u, "iii", "func_80007270", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
                                sp5C = (s32)pp_call_i(0x800B4200u, "i", "text_font_set", 1, pp_ai(1));
                                (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
                            }
                        else
                            {
                                (s32)pp_call_i(0x80007270u, "iii", "func_80007270", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
                                sp44 = (s32)pp_call_i(0x800B4200u, "i", "text_font_set", 1, pp_ai(2));
                                (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
                            }
                        sp8C = (s32)pp_call_i(0x800BDDFCu, "i", "font_char_width", 1, pp_ai(56)) + 1;
                        sp7F = (s8)(s32)pp_call_i(0x800B41C0u, "i", "text_spacing_set", 1, pp_ai(0));
                        sp88 = (s32)pp_call_i(0x800BDDFCu, "i", "font_char_width", 1, pp_ai(58)) + 1;
                        (s32)pp_call_i(0x800B41C0u, "i", "text_spacing_set", 1, pp_ai((u32)(s32)sp7F));
                        temp_f0 = pp_ld_f32(sp30);
                        var_v1 = (u32)sp34 * 1u + 0x80116188u;
                        if (temp_f0 < 3.0f)
                            {
                                var_v1 = (u32)sp34 * 1u + 0x80116188u;
                                temp_f4 = (temp_f0 * 192.0f) / 3.0f;
                                if (0 & 120)
                                    {
                                        if (!(0 & 120))
                                            {
                                                var_t8 = (s32)((u32)pp_f2i_s32(temp_f4 - 2.1474836e9f) | 2147483648u);
                                            }
                                        else
                                            {
                                                goto block_21;
                                            }
                                    }
                                else
                                    {
                                        var_t8 = pp_f2i_s32(temp_f4);
                                        if (var_t8 < 0)
                                            {
block_21:
                                                var_t8 = -1;
                                            }
                                    }
                                pp_st_s8(var_v1 + 3 * 1u, (s8)var_t8);
                            }
                        else
                            {
                                pp_st_s8(var_v1 + 3 * 1u, (s8)192);
                            }
                        temp_t8_2 = sp80 * 8;
                        temp_v0 = (s16)(sp8C * 7 + sp88 * 2);
                        pp_st_s16(arg0 + 14 * 1u, (s16)(pp_ld_s32(0x80115EA8u + (u32)((s16)pp_ld_u16(0x80151AD0u) << 5) * 1u + (u32)temp_t8_2 * 1u + (u32)-32 * 1u) - pp_div_s32(temp_v0, 2)));
                        pp_st_s16(arg0 + 20 * 1u, temp_v0);
                        pp_st_s16(arg0 + 16 * 1u, (s16)pp_ld_s32(0x80115EA8u + (u32)((s16)pp_ld_u16(0x80151AD0u) << 5) * 1u + (u32)temp_t8_2 * 1u + (u32)-28 * 1u));
                        sp30 = var_v1;
                        pp_st_s16(arg0 + 22 * 1u, (s16)(s32)pp_call_i(0x800B3F50u, "", "text_line_height", 0));
                        pp_st_s16(arg0 + 18 * 1u, 100);
                        pp_st_u32(arg0 + 4 * 1u, var_v1);
                        pp_st_u8(arg0 + 24 * 1u, pp_ld_u8(var_v1 + 3 * 1u));
                        pp_call_v(0x80094EC8u, "i", "UpdateBlit", 1, pp_ai(arg0));
                    }
            }
        return 1;
    }
}

PPRet pp_thunk_hud_laptime_box_anim(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_hud_laptime_box_anim(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_hud_laptime_box_anim = { "hud_laptime_box_anim", 0x80108154u, "i", 'i', 32, pp_thunk_hud_laptime_box_anim, 'g' };
