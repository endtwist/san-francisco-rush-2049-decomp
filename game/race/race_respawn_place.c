/* game/race/race_respawn_place.c — HAND override (wave-2 ui).
 *   ROM addr : 0x800D3B28   size: 4700 bytes
 *   started from: SFRush2049-decomp/cloud/work/frontier/dot_camera_path_contracts/group.c : stunt_combo_display (attempt, port.py slice)
 *   why: m2c-style attempt (cloud/work/frontier/dot_camera_path_contracts) stores the per-player flag at 0x8014A96C+i*2056 as a byte; ROM 800D3E98 is sh (halfword)
 * Fixed by hand against the ROM disassembly (tools/port2/ui/mipsdis.py stunt_combo_display);
 * validated by the oracle (game/tests/oracle_ui/test.sh). */
#include "pp_rt.h"

void pp_race_respawn_place(u32 arg0);

/* stunt_combo_display @ 0x800D3B28: mechanically ported by port.py */
void pp_race_respawn_place(u32 arg0)
{
    PP_FRAME(_fp, 48);
    {
        s16 sp186;
        s32 sp154;
        f32 sp12C;
        f32 sp128;
        s32 sp114;
        f32 spF4;
        f32 spF0;
        f32 spB0;
        f32 spAC;
        u32 sp74;
        u32 sp70;
        u32 sp6C;
        u32 sp68;
        u32 sp64;
        u32 temp_a1;
        u32 temp_a2;
        u32 temp_a2_2;
        u32 temp_v0;
        u32 temp_v0_2;
        u32 temp_v1_2;
        f32 temp_f0;
        f32 temp_f0_2;
        f32 temp_f0_3;
        f32 temp_f0_4;
        f32 temp_f10;
        f32 temp_f12;
        f32 temp_f12_2;
        f32 temp_f14;
        f32 temp_f2;
        f32 temp_f2_2;
        f32 temp_f2_3;
        f32 var_f0;
        f32 var_f10;
        f32 var_f10_2;
        f32 var_f14;
        f32 var_f14_2;
        f32 var_f16;
        f32 var_f16_2;
        s16 temp_a3;
        s16 temp_a3_2;
        s16 temp_a3_3;
        s16 temp_a3_4;
        s16 temp_t2;
        s16 temp_v0_10;
        s16 temp_v0_4;
        s16 temp_v0_7;
        s16 temp_v0_8;
        s16 temp_v0_9;
        s16 var_a2;
        s16 var_v0_3;
        s16 var_v0_4;
        s32 var_v1_2;
        s32 temp_f6;
        s32 temp_t8;
        s32 temp_v1;
        s32 var_a1;
        s32 var_t1;
        s32 var_v0;
        s32 var_v1;
        u32 temp_v0_5;
        s32 var_a0;
        u8 temp_t7;
        u8 temp_t9;
        u32 temp_a0;
        u32 temp_t1;
        u32 temp_t3;
        u32 temp_v0_11;
        u32 temp_v0_3;
        u32 temp_v0_6;
        u32 var_a0_2;
        u32 var_t3;
        u32 var_t3_2;
        u32 var_v0_2;
        sp186 = pp_ld_s16(arg0 + 1990 * 1u);
        if (pp_ld_s8(0x80142760u) == 0 || pp_ld_f32(arg0 + 1728 * 1u) == 0.0f || pp_ld_s8(arg0 + 1740 * 1u) != 0)
            {
                pp_st_s8(arg0 + 1740 * 1u, 0);
                temp_t8 = pp_ld_u8(0x80153E8Fu + (u32)(sp186 * 8) * 1u) == 6;
                sp114 = temp_t8;
                if (temp_t8 != 0)
                    {
                        temp_v0 = (u32)(pp_ld_s16(arg0 + 1990 * 1u) * 4) * 1u + 0x80117360u;
                        if (pp_ld_f32(arg0 + 1812 * 1u) < pp_ld_f32(temp_v0))
                            {
                                pp_st_f32(temp_v0, 0.0f);
                            }
                    }
                var_v1 = 0;
                if (sp114 != 0 && pp_ld_s8(arg0 + 1741 * 1u) == 0 && pp_ld_s8(0x801407B0u) != 0)
                    {
                        temp_v0_2 = (u32)(pp_ld_s16(arg0 + 1990 * 1u) * 4) * 1u + 0x80117360u;
                        temp_f0 = pp_ld_f32(arg0 + 1812 * 1u);
                        if (pp_ld_f32(temp_v0_2) + 2.0f < temp_f0 && pp_ld_s8(0x80142760u) == 0)
                            {
                                var_v1 = 1;
                                pp_st_f32(temp_v0_2, temp_f0);
                            }
                    }
                pp_st_s8(arg0 + 1741 * 1u, 0);
                if (pp_ld_f32(arg0 + 1728 * 1u) == 0.0f)
                    {
                        pp_st_f32(arg0 + 1748 * 1u, pp_ld_f32(arg0 + 1644 * 1u));
                        pp_st_f32(arg0 + 1752 * 1u, pp_ld_f32(arg0 + 1648 * 1u));
                        pp_st_f32(arg0 + 1756 * 1u, pp_ld_f32(arg0 + 1652 * 1u));
                        pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai(arg0 + 1656 * 1u), pp_ai(arg0 + 1760 * 1u));
                        if (pp_ld_s32(0x8014A110u) == 6 || pp_ld_s32(0x8014A110u) == 4 || pp_ld_s32(0x8014A110u) == 5 || (sp114 == 0 && pp_ld_s16(arg0 + 1744 * 1u) >= 6))
                            {
                                pp_st_f32(arg0 + 1796 * 1u, 0.0f);
                                pp_st_f32(arg0 + 1800 * 1u, 0.0f);
                                pp_st_f32(arg0 + 1804 * 1u, 0.0f);
                            }
                        else
                            {
                                temp_v0_3 = 0x801210E8u + (u32)(pp_ld_s16(arg0 + 1744 * 1u) * 12) * 1u;
                                pp_st_f32(arg0 + 1796 * 1u, pp_ld_f32(temp_v0_3 + 0 * 1u));
                                pp_st_f32(arg0 + 1800 * 1u, pp_ld_f32(temp_v0_3 + 4 * 1u));
                                pp_st_f32(arg0 + 1804 * 1u, pp_ld_f32(temp_v0_3 + 8 * 1u));
                            }
                        pp_st_s16(arg0 + 1732 * 1u, -1);
                        pp_call_v(0x800D11BCu, "i", "syminit", 1, pp_ai(arg0));
                        if (pp_ld_s32(0x801174B4u) & 8)
                            {
                                temp_v0_4 = pp_ld_s16(0x80152818u + (u32)(sp186 * 952) * 1u + 828 * 1u);
                                temp_t7 = pp_ld_u8((u32)(pp_ld_s32(0x8012E5ECu + (u32)(temp_v0_4 * 8) * 1u) + pp_ld_s16(0x80151CE8u + (u32)(pp_ld_s16(arg0 + 2018 * 1u) * 80) * 1u + (u32)(temp_v0_4 * 2) * 1u + 48 * 1u) * 8) + 6 * 1u);
                                var_f10 = (f32)temp_t7;
                                if (temp_t7 < 0)
                                    {
                                        var_f10 = var_f10 + 4.2949673e9f;
                                    }
                                temp_f6 = pp_f2i_s32((var_f10 * 1.4666667f) / 2.0f);
                                pp_st_s32(arg0 + 1724 * 1u, temp_f6);
                                temp_f0_2 = (f32)temp_f6;
                                pp_st_f32(arg0 + 156 * 1u, temp_f0_2);
                                pp_st_f32(arg0 + 72 * 1u, temp_f0_2);
                                pp_st_f32(arg0 + 168 * 1u, (f32)temp_f6);
                                pp_st_f32(arg0 + 1144 * 1u, pp_ld_f32(arg0 + 156 * 1u) / pp_ld_f32(arg0 + 1072 * 1u));
                                pp_st_f32(arg0 + 180 * 1u, (f32)temp_f6);
                                pp_st_f32(arg0 + 1236 * 1u, pp_ld_f32(arg0 + 168 * 1u) / pp_ld_f32(arg0 + 1164 * 1u));
                                pp_st_f32(arg0 + 192 * 1u, (f32)temp_f6);
                                pp_st_f32(arg0 + 1328 * 1u, pp_ld_f32(arg0 + 180 * 1u) / pp_ld_f32(arg0 + 1256 * 1u));
                                pp_st_f32(arg0 + 1420 * 1u, pp_ld_f32(arg0 + 192 * 1u) / pp_ld_f32(arg0 + 1348 * 1u));
                            }
                        pp_st_s16(0x8014A96Cu + (u32)(sp186 * 2056) * 1u, 1);  /* ROM 800D3E98: sh */
                        return;
                    }
                if (var_v1 != 0)
                    {
                        pp_st_s32(arg0 + 1724 * 1u, 0);
                        temp_a0 = arg0 + 1952 * 1u;
                        pp_st_f32(arg0 + 1632 * 1u, pp_ld_f32(arg0 + 556 * 1u));
                        pp_st_f32(arg0 + 1636 * 1u, pp_ld_f32(arg0 + 560 * 1u));
                        pp_st_f32(arg0 + 1640 * 1u, pp_ld_f32(arg0 + 564 * 1u));
                        sp68 = temp_a0;
                        pp_call_v(0x800C4180u, "ii", "matrix_heading", 2, pp_ai(temp_a0), pp_ai(_fp + 28));
                        temp_a2 = arg0 + 1656 * 1u;
                        sp70 = temp_a2;
                        pp_st_f32(_fp + 28, -pp_ld_f32(_fp + 28));
                        temp_v0_5 = pp_call_i(0x800C4200u, "iii", "camera_trigger_check", 3, pp_ai(arg0 + 1632 * 1u), pp_ai(_fp + 36), pp_ai(temp_a2));
                        if (temp_v0_5 != 0)
                            {
                                if (pp_ld_u16(temp_v0_5) & 8192)
                                    {
                                        var_v0 = 1;
                                    }
                                else
                                    {
                                        pp_call_v(0x800C4180u, "ii", "matrix_heading", 2, pp_ai(sp70), pp_ai(_fp + 32));
                                        spF4 = pp_call_f(0x80008730u, "f", "sinf", 1, pp_af(pp_ld_f32(_fp + 28) + pp_ld_f32(_fp + 32)));
                                        var_f14 = pp_call_f(0x800088F0u, "f", "cosf", 1, pp_af(pp_ld_f32(_fp + 28) + pp_ld_f32(_fp + 32)));
                                        goto block_31;
                                    }
                            }
                        else
                            {
                                spF4 = pp_call_f(0x80008730u, "f", "sinf", 1, pp_af(pp_ld_f32(_fp + 28)));
                                spF0 = pp_call_f(0x800088F0u, "f", "cosf", 1, pp_af(pp_ld_f32(_fp + 28)));
                                pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai(0x8011418Cu), pp_ai(sp70));
                                var_f14 = spF0;
block_31:
                                pp_call_v(0x800C40E8u, "ffi", "mat3_rot02", 3, pp_af(-spF4), pp_af(var_f14), pp_ai(sp70));
                                var_v0 = 0;
                            }
                        if (var_v0 == 0)
                            {
                                pp_st_s32(arg0 + 2004 * 1u, pp_ld_s32(arg0 + 2004 * 1u) & ~16);
                                pp_st_s8(arg0 + 1600 * 1u, 0);
                                pp_st_f32(arg0 + 1636 * 1u, pp_ld_f32(arg0 + 1636 * 1u) + 1.0e1f);
                                var_t3 = (u32)(sp186 * 952) * 1u + 0x80152818u;
                                pp_st_f32(arg0 + 1804 * 1u, 0.0f);
                                pp_st_f32(arg0 + 1800 * 1u, 0.0f);
                                pp_st_f32(arg0 + 1796 * 1u, 0.0f);
                            }
                        else
                            {
                                goto block_35;
                            }
                    }
                else
                    {
                        sp68 = arg0 + 1952 * 1u;
                        sp70 = arg0 + 1656 * 1u;
block_35:
                        temp_t3 = 0x80152818u + (u32)(sp186 * 952) * 1u;
                        if (pp_ld_s8(temp_t3 + 777 * 1u) != 0)
                            {
                                sp12C = 1.1f;
                            }
                        else
                            {
                                sp12C = 0.8f;
                            }
                        pp_st_s8(arg0 + 2026 * 1u, 0);
                        pp_st_s8(temp_t3 + 776 * 1u, pp_ld_s8(arg0 + 2026 * 1u));
                        pp_st_s8(arg0 + 2027 * 1u, 0);
                        pp_st_s8(temp_t3 + 777 * 1u, pp_ld_s8(arg0 + 2027 * 1u));
                        pp_st_s8(temp_t3 + 785 * 1u, -1);
                        pp_st_s8(temp_t3 + 784 * 1u, -1);
                        pp_st_f32(temp_t3 + 780 * 1u, pp_ld_f32(arg0 + 1812 * 1u));
                        pp_st_s8(arg0 + 2015 * 1u, 1);
                        if (sp114 != 0)
                            {
                                sp74 = temp_t3;
                                pp_call_v(0x800D348Cu, "iii", "respawn_node_select", 3, pp_ai(arg0), pp_ai(_fp + 0), pp_ai(_fp + 8));
                                var_t3_2 = sp74;
                                if (pp_ld_s32(_fp + 0) >= 0 && (temp_v0_6 = pp_ld_u32(0x801407F0u + 12 /*Header16.descriptors*/) + (u32)pp_ld_s32(_fp + 0) * 16u, pp_ld_u8(temp_v0_6 + 0 * 1u) == 2))
                                    {
                                        pp_st_f32(arg0 + 1632 * 1u, (f32)pp_ld_s16(pp_ld_u32(pp_ld_u32(0x801407F0u + 12 /*Header16.descriptors*/) + (u32)pp_ld_s32(_fp + 0) * 16u + 12 /*Descriptor16.points*/) + (u32)pp_ld_s32(_fp + 8) * 6u + 0 /*Position.x*/));
                                        pp_st_f32(arg0 + 1636 * 1u, (f32)pp_ld_s16((u32)(pp_ld_s32((u32)(pp_ld_s32(0x801407F0u + 12 * 1u) + pp_ld_s32(_fp + 0) * 16) + 12 * 1u) + pp_ld_s32(_fp + 8) * 6) + 2 * 1u) + 3.0f);
                                        pp_st_s32(arg0 + 1724 * 1u, 0);
                                        pp_st_f32(arg0 + 1640 * 1u, (f32)pp_ld_s16((u32)(pp_ld_s32((u32)(pp_ld_s32(0x801407F0u + 12 * 1u) + pp_ld_s32(_fp + 0) * 16) + 12 * 1u) + pp_ld_s32(_fp + 8) * 6) + 4 * 1u));
                                        pp_call_v(0x800C46D0u, "iiii", "camera_follow_path", 4, pp_ai(1), pp_ai((u32)pp_ld_s32(_fp + 8)), pp_ai((u32)pp_ld_s32(_fp + 0)), pp_ai(sp70));
                                        var_t3 = var_t3_2;
                                        pp_st_s8(arg0 + 1600 * 1u, 0);
                                        pp_st_f32(arg0 + 1804 * 1u, 0.0f);
                                        pp_st_s32(arg0 + 2004 * 1u, pp_ld_s32(arg0 + 2004 * 1u) & ~16);
                                        pp_st_f32(arg0 + 1800 * 1u, 0.0f);
                                        pp_st_f32(arg0 + 1796 * 1u, 0.0f);
                                    }
                                else
                                    {
                                        goto block_52;
                                    }
                            }
                        else
                            {
                                var_f16 = 1.0e20f;
                                var_a2 = 0;
                                temp_t2 = pp_ld_s16(0x80152818u + (u32)(pp_ld_s16(arg0 + 1990 * 1u) * 952) * 1u + 828 * 1u);
                                spB0 = pp_ld_f32(arg0 + 1648 * 1u);
                                temp_t1 = (u32)(temp_t2 * 8) * 1u + 0x8012E5E8u;
                                spAC = pp_ld_f32(arg0 + 1652 * 1u);
                                temp_v0_7 = pp_ld_s16(arg0 + 2018 * 1u);
                                temp_a3 = pp_ld_s16(arg0 + 2020 * 1u);
                                var_a1 = temp_t2 * 2;
                                if (temp_a3 < temp_v0_7)
                                    {
                                        var_a0 = pp_ld_u16(temp_t1 + 0 * 1u);
                                        var_a1 = temp_t2 * 2;
                                    }
                                else
                                    {
                                        var_a0 = pp_ld_s16(0x80151CE8u + (u32)(temp_a3 * 80) * 1u + (u32)var_a1 * 1u + 48 * 1u);
                                    }
                                var_v1_2 = pp_ld_s16(0x80151CE8u + (u32)(temp_v0_7 * 80) * 1u + (u32)var_a1 * 1u + 48 * 1u);
                                if (var_v1_2 < var_a0)
                                    {
                                        var_v0_2 = pp_ld_u32(temp_t1 + 4 * 1u) + (u32)(var_v1_2 * 8) * 1u;
                                        do
                                            {
                                                temp_f0_3 = (f32)pp_ld_s16(var_v0_2 + 0 * 1u) - pp_ld_f32(arg0 + 1644 * 1u);
                                                temp_f2 = (f32)pp_ld_s16(var_v0_2 + 2 * 1u) - spB0;
                                                temp_f12 = (f32)pp_ld_s16(var_v0_2 + 4 * 1u) - spAC;
                                                temp_f14 = (temp_f0_3 * temp_f0_3 + temp_f2 * temp_f2) + temp_f12 * temp_f12;
                                                if (temp_f14 < var_f16)
                                                    {
                                                        var_f16 = temp_f14;
                                                        var_a2 = (s16)var_v1_2;
                                                    }
                                                var_v1_2 = var_v1_2 + 1;
                                                var_v0_2 = var_v0_2 + 8 * 1u;
                                            }
                                        while (var_v1_2 < var_a0);
                                    }
                                pp_st_s32(_fp + 0, temp_t2);
                                pp_st_s32(_fp + 8, var_a2);
                                sp74 = temp_t3;
                                pp_call_v(0x800C4C9Cu, "ii", "func_800C4C9C", 2, pp_ai(arg0), pp_ai((u32)var_a2));
                                var_t3_2 = temp_t3;
block_52:
                                pp_st_f32(arg0 + 1736 * 1u, pp_ld_f32(arg0 + 1812 * 1u));
                                if (pp_ld_s32(0x8014A110u) == 5 || pp_ld_s32(0x8014A110u) == 0 || pp_ld_s32(0x8014A110u) == 1 || pp_ld_s32(0x8014A110u) == 3 || pp_ld_s32(0x8014A110u) == 2)
                                    {
                                        pp_st_f32(0x80154390u, 0.01f);
                                    }
                                else
                                    {
                                        pp_st_f32(0x80154390u, 1.5f);
                                    }
                                temp_f2_2 = (pp_ld_f32(arg0 + 1736 * 1u) - pp_ld_f32(arg0 + 1728 * 1u)) + pp_ld_f32(0x80154390u);
                                if (pp_ld_s32(0x8014A110u) == 1 || pp_ld_s32(0x8014A110u) == 6 || pp_ld_s32(0x8014A110u) == 4 || pp_ld_s32(0x8014A110u) == 5 || pp_ld_s8(0x801407B0u) != 0)
                                    {
                                        pp_st_s32(arg0 + 1724 * 1u, 0);
                                    }
                                else
                                    if (pp_ld_s32(arg0 + 1724 * 1u) < 0)
                                        {
                                            pp_st_s32(arg0 + 1724 * 1u, 1);
                                        }
                                    else
                                        if (sp114 != 0)
                                            {
                                                if (pp_ld_s32(_fp + 0) >= 0)
                                                    {
                                                        var_a0_2 = pp_ld_u32(pp_ld_u32(0x801407F0u + 12 /*Header16.descriptors*/) + (u32)pp_ld_s32(_fp + 0) * 16u + 12 /*Descriptor16.points*/) + (u32)pp_ld_s32(_fp + 8) * 6u;
                                                    }
                                                else
                                                    {
                                                        var_a0_2 = pp_ld_u32(0x801407F0u + 4 /*Header16.points*/) + (u32)pp_ld_s32(_fp + 8) * 6u;
                                                    }
                                                sp74 = var_t3_2;
                                                sp128 = temp_f2_2;
                                                pp_st_s32(arg0 + 1724 * 1u, pp_f2i_s32((f32)pp_ld_u8((u32)(pp_ld_s32(0x8012E5ECu) + (s16)pp_call_i(0x800D2C10u, "ii", "path_nearest_point", 2, pp_ai(var_a0_2), pp_ai(0)) * 8) + 6 * 1u) * 1.4666667f));
                                            }
                                        else
                                            {
                                                temp_t9 = pp_ld_u8((u32)(pp_ld_s32(0x8012E5ECu + (u32)(pp_ld_s32(_fp + 0) * 8) * 1u) + pp_ld_s32(_fp + 8) * 8) + 6 * 1u);
                                                var_f10_2 = (f32)temp_t9;
                                                if (temp_t9 < 0)
                                                    {
                                                        var_f10_2 = var_f10_2 + 4.2949673e9f;
                                                    }
                                                pp_st_s32(arg0 + 1724 * 1u, pp_f2i_s32(var_f10_2 * 1.4666667f));
                                            }
                                var_f0 = (f32)pp_ld_s32(arg0 + 1724 * 1u);
                                if (146.66667f < var_f0)
                                    {
                                        pp_st_s32(arg0 + 1724 * 1u, 146);
                                        var_f0 = (f32)146;
                                    }
                                temp_a3_2 = pp_ld_s16(arg0 + 2020 * 1u);
                                var_t1 = pp_f2i_s32(((var_f0 * sp12C) * temp_f2_2) / 2.0e1f);
                                if (pp_ld_s16(0x80151CE8u + 4 * 1u) == temp_a3_2 && pp_ld_s16(0x80152734u) == pp_ld_s8(arg0 + 2024 * 1u) + 1 && pp_ld_s32(0x8014A110u) != 1 && pp_ld_s32(0x8014A110u) != 4 && pp_ld_s32(0x8014A110u) != 6 && pp_ld_s32(0x8014A110u) != 5)
                                    {
                                        sp154 = var_t1;
                                        sp74 = var_t3_2;
                                        temp_v1 = pp_div_s32((s32)pp_call_i(0x800D2A74u, "iiii", "path_dist_to_section", 4, pp_ai((u32)sp114), pp_ai((u32)pp_ld_s32(_fp + 0)), pp_ai((u32)pp_ld_s32(_fp + 8)), pp_ai((u32)(s32)temp_a3_2)), 2);
                                        if (temp_v1 < var_t1)
                                            {
                                                var_t1 = temp_v1;
                                            }
                                    }
                                sp74 = var_t3_2;
                                pp_call_v(0x800D2928u, "iiiiii", "path_pos_advance", 6, pp_ai((u32)sp114), pp_ai((u32)pp_ld_s32(_fp + 0)), pp_ai((u32)pp_ld_s32(_fp + 8)), pp_ai((u32)var_t1), pp_ai(_fp + 4), pp_ai(_fp + 12));
                                if (pp_ld_s32(_fp + 4) >= 0)
                                    {
                                        if (sp114 != 0)
                                            {
                                                pp_st_f32(arg0 + 1632 * 1u, (f32)pp_ld_s16(pp_ld_u32(pp_ld_u32(0x801407F0u + 12 /*Header16.descriptors*/) + (u32)pp_ld_s32(_fp + 4) * 16u + 12 /*Descriptor16.points*/) + (u32)pp_ld_s32(_fp + 12) * 6u + 0 /*Position.x*/));
                                                pp_st_f32(arg0 + 1636 * 1u, (f32)pp_ld_s16((u32)(pp_ld_s32((u32)(pp_ld_s32(0x801407F0u + 12 * 1u) + pp_ld_s32(_fp + 4) * 16) + 12 * 1u) + pp_ld_s32(_fp + 12) * 6) + 2 * 1u) + 3.0f);
                                                pp_st_f32(arg0 + 1640 * 1u, (f32)pp_ld_s16((u32)(pp_ld_s32((u32)(pp_ld_s32(0x801407F0u + 12 * 1u) + pp_ld_s32(_fp + 4) * 16) + 12 * 1u) + pp_ld_s32(_fp + 12) * 6) + 4 * 1u));
                                                if (pp_ld_s32(0x8014A110u) != 1 && pp_ld_s32(0x8014A110u) != 6 && pp_ld_s32(0x8014A110u) != 4)
                                                    {
                                                        temp_v0_8 = pp_ld_s16(0x80151CE8u + (u32)(pp_ld_s16(arg0 + 2020 * 1u) * 80) * 1u + (u32)(pp_ld_s32(_fp + 4) * 2) * 1u + 56 * 1u);
                                                        if (temp_v0_8 >= 0 && pp_ld_s32(_fp + 12) >= temp_v0_8 && (s32)pp_call_i(0x800015BCu, "", "viDeadlinePassed", 0) == 0)
                                                            {
                                                                pp_call_v(0x800D24C8u, "if", "race_countdown_display", 2, pp_ai(arg0), pp_af(pp_ld_f32(arg0 + 1812 * 1u)));
                                                            }
                                                    }
                                            }
                                        else
                                            {
                                                temp_v0_9 = pp_ld_s16(arg0 + 2018 * 1u);
                                                temp_a3_3 = pp_ld_s16(arg0 + 2020 * 1u);
                                                pp_st_f32(arg0 + 1632 * 1u, (f32)pp_ld_s16(pp_ld_u32(0x8012E5E8u + (u32)pp_ld_s32(_fp + 4) * 8u + 4 /*Route8.points*/) + (u32)pp_ld_s32(_fp + 12) * 8u + 0 /*SearchPoint.x*/));
                                                pp_st_f32(arg0 + 1636 * 1u, (f32)pp_ld_s16((u32)(pp_ld_s32(0x8012E5E8u + (u32)(pp_ld_s32(_fp + 4) * 8) * 1u + 4 * 1u) + pp_ld_s32(_fp + 12) * 8) + 2 * 1u) + 3.0f);
                                                pp_st_f32(arg0 + 1640 * 1u, (f32)pp_ld_s16((u32)(pp_ld_s32(0x8012E5E8u + (u32)(pp_ld_s32(_fp + 4) * 8) * 1u + 4 * 1u) + pp_ld_s32(_fp + 12) * 8) + 4 * 1u));
                                                if (((temp_a3_3 < temp_v0_9 && pp_ld_s32(_fp + 12) < pp_ld_s16(0x80151CE8u + (u32)(temp_v0_9 * 80) * 1u + (u32)(pp_ld_s32(_fp + 4) * 2) * 1u + 48 * 1u)) || (temp_v0_9 < temp_a3_3 && pp_ld_s32(_fp + 12) >= pp_ld_s16(0x80151CE8u + (u32)(temp_a3_3 * 80) * 1u + (u32)(pp_ld_s32(_fp + 4) * 2) * 1u + 48 * 1u))) && (s32)pp_call_i(0x800015BCu, "", "viDeadlinePassed", 0) == 0)
                                                    {
                                                        pp_call_v(0x800D24C8u, "if", "race_countdown_display", 2, pp_ai(arg0), pp_af(pp_ld_f32(arg0 + 1812 * 1u)));
                                                    }
                                            }
                                    }
                                else
                                    {
                                        pp_st_f32(arg0 + 1632 * 1u, (f32)pp_ld_s16(pp_ld_u32(0x801407F0u + 4 /*Header16.points*/) + (u32)pp_ld_s32(_fp + 12) * 6u + 0 /*Position.x*/));
                                        pp_st_f32(arg0 + 1636 * 1u, (f32)pp_ld_s16((u32)(pp_ld_s32(0x801407F0u + 4 * 1u) + pp_ld_s32(_fp + 12) * 6) + 2 * 1u) + 3.0f);
                                        pp_st_f32(arg0 + 1640 * 1u, (f32)pp_ld_s16((u32)(pp_ld_s32(0x801407F0u + 4 * 1u) + pp_ld_s32(_fp + 12) * 6) + 4 * 1u));
                                        if (pp_ld_s32(0x8014A110u) != 1 && pp_ld_s32(0x8014A110u) != 6 && pp_ld_s32(0x8014A110u) != 4 && (((temp_v0_10 = pp_ld_s16(arg0 + 2018 * 1u), temp_a3_4 = pp_ld_s16(arg0 + 2020 * 1u), (temp_a3_4 < temp_v0_10) != 0) && pp_ld_s32(_fp + 12) < pp_ld_s16(0x80151CE8u + (u32)(temp_v0_10 * 80) * 1u + 46 * 1u)) || (temp_v0_10 < temp_a3_4 && pp_ld_s32(_fp + 12) >= pp_ld_s16(0x80151CE8u + (u32)(temp_a3_4 * 80) * 1u + 46 * 1u))) && (s32)pp_call_i(0x800015BCu, "", "viDeadlinePassed", 0) == 0)
                                            {
                                                pp_call_v(0x800D24C8u, "if", "race_countdown_display", 2, pp_ai(arg0), pp_af(pp_ld_f32(arg0 + 1812 * 1u)));
                                            }
                                    }
                                if (pp_ld_s32(0x8014A110u) != 1 && pp_ld_s32(0x8014A110u) != 6 && pp_ld_s32(0x8014A110u) != 4 && pp_ld_s32(0x8014A110u) != 5)
                                    {
                                        pp_st_s32(arg0 + 1724 * 1u, 58);
                                    }
                                pp_call_v(0x800C46D0u, "iiii", "camera_follow_path", 4, pp_ai((u32)sp114), pp_ai((u32)pp_ld_s32(_fp + 12)), pp_ai((u32)pp_ld_s32(_fp + 4)), pp_ai(sp70));
                                var_t3 = sp74;
                                if (sp114 != 0)
                                    {
                                        if (pp_ld_s32(0x8014A110u) == 2)
                                            {
                                                pp_st_f32(arg0 + 1796 * 1u, pp_ld_f32(0x801210E8u + 72 * 1u));
                                                pp_st_f32(arg0 + 1800 * 1u, pp_ld_f32(0x801210E8u + 76 * 1u));
                                                pp_st_f32(arg0 + 1804 * 1u, pp_ld_f32(0x801210E8u + 80 * 1u));
                                            }
                                        else
                                            {
                                                temp_v0_11 = 0x801210E8u + (u32)(pp_ld_s16(arg0 + 1990 * 1u) * 12) * 1u;
                                                pp_st_f32(arg0 + 1796 * 1u, pp_ld_f32(temp_v0_11 + 72 * 1u));
                                                pp_st_f32(arg0 + 1800 * 1u, pp_ld_f32(temp_v0_11 + 76 * 1u));
                                                pp_st_f32(arg0 + 1804 * 1u, pp_ld_f32(temp_v0_11 + 80 * 1u));
                                            }
                                        if (pp_ld_s32(0x8014A110u) != 6 && pp_ld_s32(0x8014A110u) != 4 && pp_ld_s32(0x8014A110u) != 5 && pp_ld_s8(0x801407B0u) == 0)
                                            {
                                                pp_call_v(0x8009E820u, "iii", "vec3_mul_mat3", 3, pp_ai(arg0 + 1796 * 1u), pp_ai(_fp + 16), pp_ai(sp70));
                                                var_t3 = sp74;
                                                pp_st_f32(arg0 + 1632 * 1u, pp_ld_f32(_fp + 16 + 0 * 4u) + pp_ld_f32(arg0 + 1632 * 1u));
                                                pp_st_f32(arg0 + 1636 * 1u, pp_ld_f32(_fp + 16 + 1 * 4u) + pp_ld_f32(arg0 + 1636 * 1u));
                                                pp_st_f32(arg0 + 1640 * 1u, pp_ld_f32(_fp + 16 + 2 * 4u) + pp_ld_f32(arg0 + 1640 * 1u));
                                            }
                                        else
                                            {
                                                pp_st_f32(arg0 + 1796 * 1u, 0.0f);
                                                pp_st_f32(arg0 + 1800 * 1u, 0.0f);
                                                pp_st_f32(arg0 + 1804 * 1u, 0.0f);
                                            }
                                    }
                                pp_st_f32(arg0 + 1796 * 1u, 0.0f);
                                pp_st_f32(arg0 + 1800 * 1u, 0.0f);
                                pp_st_f32(arg0 + 1804 * 1u, 0.0f);
                            }
                    }
                temp_a2_2 = arg0 + 1692 * 1u;
                sp6C = temp_a2_2;
                sp74 = var_t3;
                pp_call_v(0x800D14F4u, "ii", "make_quat_from_uvs", 2, pp_ai(arg0 + 748 * 1u), pp_ai(temp_a2_2));
                temp_a1 = arg0 + 1708 * 1u;
                sp64 = temp_a1;
                pp_call_v(0x800D14F4u, "ii", "make_quat_from_uvs", 2, pp_ai(sp70), pp_ai(temp_a1));
                var_f14_2 = 0.0f;
                var_f16_2 = 0.0f;
                var_v0_3 = 0;
                do
                    {
                        temp_f2_3 = pp_ld_f32(temp_a1 + (u32)var_v0_3 * 4u);
                        temp_f12_2 = pp_ld_f32(temp_a2_2 + (u32)var_v0_3 * 4u);
                        temp_f0_4 = temp_f12_2 - temp_f2_3;
                        var_v0_3 = (s16)(var_v0_3 + 1);
                        var_f16_2 = var_f16_2 + fabsf(temp_f0_4);
                        var_f14_2 = var_f14_2 + fabsf(temp_f2_3 + temp_f12_2);
                    }
                while (var_v0_3 < 4);
                var_v0_4 = 0;
                if (var_f14_2 < var_f16_2)
                    {
                        do
                            {
                                temp_v1_2 = temp_a1 + (u32)var_v0_4 * 4u;
                                temp_f10 = pp_ld_f32(temp_v1_2);
                                var_v0_4 = (s16)(var_v0_4 + 1);
                                pp_st_f32(temp_v1_2, -temp_f10);
                            }
                        while (var_v0_4 < 4);
                    }
                pp_st_s16(arg0 + 1732 * 1u, 0);
                sp74 = var_t3;
                pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai(sp68), pp_ai(arg0 + 1760 * 1u));
                pp_st_f32(arg0 + 1748 * 1u, pp_ld_f32(arg0 + 1940 * 1u));
                pp_st_f32(arg0 + 1752 * 1u, pp_ld_f32(arg0 + 1944 * 1u));
                pp_st_f32(arg0 + 1756 * 1u, pp_ld_f32(arg0 + 1948 * 1u));
                pp_st_f32(_fp + 16 + 0 * 4u, pp_ld_f32(arg0 + 544 * 1u));
                pp_st_f32(_fp + 16 + 1 * 4u, pp_ld_f32(arg0 + 548 * 1u));
                pp_st_f32(_fp + 16 + 2 * 4u, pp_ld_f32(arg0 + 552 * 1u));
                pp_call_v(0x800D11BCu, "i", "syminit", 1, pp_ai(arg0));
                pp_st_f32(arg0 + 1484 * 1u, 0.0f);
                pp_st_f32(arg0 + 196 * 1u, 0.0f);
                pp_st_s16(arg0 + 1580 * 1u, 0);
                pp_st_s16(var_t3 + 836 * 1u, 0);
                pp_st_s16(arg0 + 1582 * 1u, 0);
                pp_st_f32(arg0 + 208 * 1u, 0.0f);
                pp_st_f32(arg0 + 1488 * 1u, 0.0f);
                pp_st_s16(var_t3 + 838 * 1u, 0);
                pp_st_s16(arg0 + 1584 * 1u, 0);
                pp_st_f32(arg0 + 220 * 1u, 0.0f);
                pp_st_f32(arg0 + 1492 * 1u, 0.0f);
                pp_st_s16(var_t3 + 840 * 1u, 0);
                pp_st_s16(arg0 + 1586 * 1u, 0);
                pp_st_f32(arg0 + 232 * 1u, 0.0f);
                pp_st_f32(arg0 + 1496 * 1u, 0.0f);
                pp_st_s16(var_t3 + 842 * 1u, 0);
                pp_st_s8(arg0 + 1602 * 1u, 0);
                pp_st_s8(arg0 + 1601 * 1u, 0);
                pp_st_s8(arg0 + 1603 * 1u, pp_ld_s8(arg0 + 1602 * 1u));
                pp_st_f32(arg0 + 544 * 1u, pp_ld_f32(_fp + 16 + 0 * 4u));
                pp_st_f32(arg0 + 548 * 1u, pp_ld_f32(_fp + 16 + 1 * 4u));
                pp_st_f32(arg0 + 552 * 1u, pp_ld_f32(_fp + 16 + 2 * 4u));
                pp_st_s8(var_t3 + 237 * 1u, 1);
            }
    }
}

PPRet pp_thunk_race_respawn_place(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_race_respawn_place(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_race_respawn_place = { "race_respawn_place", 0x800D3B28u, "i", 'v', 32, pp_thunk_race_respawn_place, 'o' };
