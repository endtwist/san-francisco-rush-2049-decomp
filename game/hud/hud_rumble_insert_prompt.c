/*
 * hud_rumble_insert_prompt — shows the INSERT RUMBLE PAK message box for players without a pak.
 *
 * Measures the message (string table +904) with font 11, or font 12 when it is wider than the screen. For each player, in a running race
 * (game state 0x200000) with the walker enabled and the player's pak byte (0x80144036 + 772 * port) zero, it creates a box around the player's
 * anchor (once); otherwise it clears the box handle and its sound handles.
 *
 * ROM: 0x80106874 (712 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

s32 pp_hud_rumble_insert_prompt(s32 arg0);

s32 pp_hud_rumble_insert_prompt(s32 arg0)
{
    {
        s16 var_t4;
        u32 var_s2;
        s32 temp_a0;
        s32 temp_s4;
        s32 temp_t1;
        s32 temp_t2;
        s32 temp_t3;
        s32 temp_v0;
        s32 temp_v0_2;
        s32 temp_v0_3;
        s32 temp_v1;
        s32 var_a0;
        s32 var_s1;
        s32 var_s5;
        s32 var_v0;
        s32 var_v1;
        u32 temp_s0;
        u32 temp_t0;
        rom_osRecvMesg(0x801461D0u, 0, 1);
        text_font_set(11);
        rom_osSendMesg(0x801461D0u, 0, 0);
        temp_v0 = text_width(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 904 * 1u), -1);
        var_s5 = temp_v0;
        if ((s16)pp_ld_u16(0x80151AD0u) >= 3)
            {
                var_v1 = 160;
            }
        else
            {
                var_a0 = 320;
                if ((s16)pp_ld_u16(0x80151AD0u) >= 2)
                    {
                        var_a0 = 240;
                    }
                var_v1 = var_a0;
            }
        if (var_v1 + 8 < temp_v0)
            {
                rom_osRecvMesg(0x801461D0u, 0, 1);
                text_font_set(12);
                rom_osSendMesg(0x801461D0u, 0, 0);
                var_s5 = text_width(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 904 * 1u), -1);
            }
        var_t4 = (s16)pp_ld_u16(0x80151AD0u);
        temp_s4 = text_line_height();
        var_s1 = 0;
        if (var_t4 > 0)
            {
                var_s2 = 0x80154350u;
                do
                    {
                        if ((pp_ld_s32(0x801174B4u) & 2097152) && LD(walk_disable) == 0 && pp_ld_u8(0x80144036u + (u32)(pp_ld_u8(0x8014A119u + (u32)(var_s1 * 76) * 1u) * 772) * 1u) == 0)
                            {
                                temp_v1 = var_s1 * 8;
                                if (pp_ld_s32(var_s2) == 0)
                                    {
                                        temp_t0 = (u32)((var_t4 << 5) + temp_v1) * 1u + 0x80115FA8u;
                                        temp_v0_2 = pp_ld_s32(temp_t0 + (u32)-32 * 1u);
                                        temp_t1 = pp_ld_s32(temp_t0 + (u32)-28 * 1u);
                                        temp_t2 = pp_div_s32(var_s5, 2);
                                        temp_s0 = (u32)temp_v1 * 1u + 0x80116198u;
                                        temp_t3 = pp_div_s32(temp_s4, 2);
                                        temp_v0_3 = ui_box_create(temp_v0_2 - temp_t2 - 8, temp_t1 - temp_t3 - 4, temp_t2 + temp_v0_2 + 8, temp_t3 + temp_t1 + 4, 255, 0, var_s1, 1);
                                        pp_st_s32(var_s2, temp_v0_3);
                                        ui_box_text_pair_set(temp_v0_3, temp_s0, temp_s0 + 4 * 1u);
                                        goto block_16;
                                    }
                            }
                        else
                            {
                                temp_a0 = pp_ld_s32(var_s2);
                                if (temp_a0 != 0)
                                    {
                                        ui_box_release(temp_a0);
                                        pp_st_s32(var_s2, 0);
block_16:
                                        var_t4 = (s16)pp_ld_u16(0x80151AD0u);
                                    }
                            }
                        var_s1 = var_s1 + 1;
                        var_s2 = var_s2 + 1 * 4u;
                    }
                while (var_s1 < var_t4);
            }
        var_v0 = 1;
        if (pp_ld_s32(0x801174B4u) & 4194304)
            {
                pp_st_s32((u32)arg0 + 40 * 1u, 0);
                if (pp_ld_s8((u32)arg0 + 26 * 1u) != 1)
                    {
                        pp_st_s8((u32)arg0 + 26 * 1u, 1);
                        UpdateBlit(arg0);
                    }
                var_v0 = 0;
            }
        return var_v0;
    }
}

PPRet pp_thunk_hud_rumble_insert_prompt(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_hud_rumble_insert_prompt((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_hud_rumble_insert_prompt = { "hud_rumble_insert_prompt", 0x80106874u, "i", 'i', 32, pp_thunk_hud_rumble_insert_prompt, 'g' };
