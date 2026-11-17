/* wave-2 ui (docs/040 A.2/B.4 behavioural identity; game/tests/oracle_ui/STATUS.md)
 *   function : menu_input_process
 *   ROM addr : 0x800B6BEC   size: 1280 bytes   image: game
 *   source   : SFRush2049-decomp/src/blob/groups/codex_defaults_a16/group.c : menu_input_process (draft_c, whole)
 *   oracle   : PASS 73/73 differentials on game/tests/oracle_ui/test/cases.txt
 * Written by tools/port2/ui/choose.py from a tools/port/port.py transform (or a
 * hand override in game/frontend/). Do not edit: fix the override. */
#include "pp_rt.h"

static void pp_func_800B6748(u32 rgba, u32 amount, u32 x, u32 y, u32 bank, u32 mode, u32 variant);
void pp_menu_input_process(u32 arg0, s16 arg1);

static /* func_800B6748 @ 0x800B6748: mechanically ported by port.py */
void pp_func_800B6748(u32 rgba, u32 amount, u32 x, u32 y, u32 bank, u32 mode, u32 variant)
{
    {
        pp_st_u8(rgba + 0 * 1u, pp_st_u8(rgba + 1 * 1u, pp_st_u8(rgba + 2 * 1u, 230)));
        pp_st_u8(rgba + 3 * 1u, 255);
        pp_st_f32(amount, -1.0f);
        pp_st_s16(x, 0);
        pp_st_s16(y, 0);
        pp_st_s8(bank, -1);
        pp_st_s8(mode, -1);
        pp_st_s8(variant, -1);
    }
}

/* menu_input_process @ 0x800B6BEC: mechanically ported by port.py */
void pp_menu_input_process(u32 arg0, s16 arg1)
{
    PP_FRAME(_fp, 256);
    {
        s32 sp170;
        s32 needed;
        f32 temp_f0;
        s32 temp_t6;
        s32 temp_t6_2;
        s32 temp_t6_3;
        s32 temp_t6_4;
        s32 temp_t7;
        s32 temp_t7_2;
        s32 temp_t7_3;
        s32 temp_t7_4;
        s32 temp_t7_5;
        s32 temp_t7_6;
        s32 temp_t8;
        s32 temp_t9;
        s32 temp_t9_2;
        s32 temp_t9_3;
        s32 temp_v0;
        s32 temp_v0_5;
        s32 var_v1;
        s8 temp_v0_2;
        s8 temp_v0_3;
        u32 temp_v0_4;
        if (pp_ld_f32(0x80114744u) >= 0.0f)
            {
                temp_v0 = (s32)pp_call_i(0x800B66B0u, "ii", "func_800B66B0", 2, pp_ai(arg0), pp_ai((u32)arg1));
                pp_call_v(0x800B6788u, "ii", "audio_doppler_calc", 2, pp_ai(arg0), pp_ai((u16)temp_v0));
                return;
            }
        if (pp_ld_s8(0x8011473Cu) != 0)
            {
                if (arg1 < 0)
                    {
                        (s32)pp_call_i(0x800A473Cu, "ii", "func_800A473C", 2, pp_ai(_fp + 0), pp_ai(arg0));
                    }
                else
                    {
                        (s32)pp_call_i(0x80092DCCu, "iii", "func_80092DCC", 3, pp_ai(_fp + 0), pp_ai(arg0), pp_ai((u32)(s32)arg1));
                    }
            }
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
        if (pp_ld_s8(0x8011474Cu) == 0)
            {
                pp_st_s8(0x8011474Cu, 1);
                pp_st_s32(0x80149DD0u, 0);
                pp_func_800B6748(0x80153F60u, 0x80153F80u, 0x80153FD0u, 0x80154180u, 0x80154184u, 0x80154194u, 0x8015419Cu);
            }
        needed = 0;
        if (pp_ld_s8(0x80154184u) != pp_ld_s8(0x80149DA0u))
            {
                needed = needed + 2;
            }
        if (pp_ld_s8(0x80154194u) != pp_ld_s8(0x80149B60u))
            {
                needed = needed + 2;
            }
        if (pp_ld_s8(0x8015419Cu) != pp_ld_s8(0x80149B70u))
            {
                needed = needed + 2;
            }
        if (pp_ld_s16(0x80153FD0u) != pp_ld_s16(0x80149D92u) || pp_ld_s16(0x80154180u) != pp_ld_s16(0x80149D9Eu))
            {
                needed = needed + 5;
            }
        if (pp_ld_f32(0x80153F80u) != pp_ld_f32(0x80114748u))
            {
                needed = needed + 5;
            }
        if (pp_ld_s32(0x80153F60u) != pp_ld_s32(0x80149B48u))
            {
                needed = needed + 5;
            }
        temp_v0 = (s32)pp_call_i(0x800B66B0u, "ii", "func_800B66B0", 2, pp_ai(arg0), pp_ai((u32)arg1));
        var_v1 = pp_ld_s32(0x80149DD0u);
        if (var_v1 + (needed + temp_v0 + 2) >= 800)
            {
                (s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
                return;
            }
        if (pp_ld_s8(0x80154184u) != pp_ld_s8(0x80149DA0u))
            {
                pp_st_s8(0x80154184u, pp_ld_s8(0x80149DA0u));
                temp_t7 = var_v1 + 1;
                pp_st_u8(0x80149DD8u + (u32)var_v1 * 1u, 0);
                pp_st_s32(0x80149DD0u, temp_t7);
                pp_st_u8(0x80149DD8u + (u32)temp_t7 * 1u, (u8)pp_ld_s8(0x80149DA0u));
                var_v1 = temp_t7 + 1;
                pp_st_s32(0x80149DD0u, var_v1);
            }
        temp_v0_2 = pp_ld_s8(0x80149B60u);
        if (pp_ld_s8(0x80154194u) != temp_v0_2)
            {
                pp_st_s8(0x80154194u, temp_v0_2);
                temp_t9 = var_v1 + 1;
                pp_st_u8(0x80149DD8u + (u32)var_v1 * 1u, 1);
                pp_st_s32(0x80149DD0u, temp_t9);
                pp_st_u8(0x80149DD8u + (u32)temp_t9 * 1u, (u8)temp_v0_2);
                var_v1 = temp_t9 + 1;
                pp_st_s32(0x80149DD0u, var_v1);
            }
        temp_v0_3 = pp_ld_s8(0x80149B70u);
        if (pp_ld_s8(0x8015419Cu) != temp_v0_3)
            {
                pp_st_s8(0x8015419Cu, temp_v0_3);
                temp_t7_2 = var_v1 + 1;
                pp_st_u8(0x80149DD8u + (u32)var_v1 * 1u, 2);
                pp_st_s32(0x80149DD0u, temp_t7_2);
                pp_st_u8(0x80149DD8u + (u32)temp_t7_2 * 1u, (u8)temp_v0_3);
                var_v1 = temp_t7_2 + 1;
                pp_st_s32(0x80149DD0u, var_v1);
            }
        if (pp_ld_s16(0x80153FD0u) != pp_ld_s16(0x80149D92u) || pp_ld_s16(0x80154180u) != pp_ld_s16(0x80149D9Eu))
            {
                pp_st_u8(0x80149DD8u + (u32)var_v1 * 1u, 3);
                temp_t6 = var_v1 + 1;
                pp_st_s32(0x80149DD0u, temp_t6);
                temp_t6_2 = temp_t6 + 1;
                pp_st_u8(0x80149DD8u + (u32)temp_t6 * 1u, (u8)(s8)(pp_ld_s16(0x80149D92u) >> 8));
                temp_t9_2 = temp_t6_2 + 1;
                pp_st_u8(0x80149DD8u + (u32)temp_t6_2 * 1u, (u8)(s8)pp_ld_s16(0x80149D92u));
                pp_st_s32(0x80149DD0u, temp_t6_2);
                pp_st_s32(0x80149DD0u, temp_t9_2);
                temp_t9_3 = temp_t9_2 + 1;
                pp_st_u8(0x80149DD8u + (u32)temp_t9_2 * 1u, (u8)(s8)(pp_ld_s16(0x80149D9Eu) >> 8));
                pp_st_s32(0x80149DD0u, temp_t9_3);
                var_v1 = temp_t9_3 + 1;
                pp_st_u8(0x80149DD8u + (u32)temp_t9_3 * 1u, (u8)(s8)pp_ld_s16(0x80149D9Eu));
                pp_st_s32(0x80149DD0u, var_v1);
                pp_st_s16(0x80153FD0u, pp_ld_s16(0x80149D92u));
                pp_st_s16(0x80154180u, pp_ld_s16(0x80149D9Eu));
            }
        temp_f0 = pp_ld_f32(0x80114748u);
        temp_t7_3 = var_v1 + 1;
        if (pp_ld_f32(0x80153F80u) != temp_f0)
            {
                pp_st_f32(0x80153F80u, temp_f0);
                pp_st_u8(0x80149DD8u + (u32)var_v1 * 1u, 4);
                temp_v0_4 = pp_ld_u32(0x80114748u + 0 * 1u);
                pp_st_s32(0x80149DD0u, temp_t7_3);
                pp_st_u8(0x80149DD8u + (u32)temp_t7_3 * 1u, (u8)(s8)(temp_v0_4 >> 24));
                temp_t7_4 = temp_t7_3 + 1;
                pp_st_s32(0x80149DD0u, temp_t7_4);
                pp_st_u8(0x80149DD8u + (u32)temp_t7_4 * 1u, (u8)(s8)(temp_v0_4 >> 16));
                temp_t7_5 = temp_t7_4 + 1;
                pp_st_s32(0x80149DD0u, temp_t7_5);
                temp_t7_6 = temp_t7_5 + 1;
                pp_st_u8(0x80149DD8u + (u32)temp_t7_5 * 1u, (u8)(s8)(temp_v0_4 >> 8));
                pp_st_s32(0x80149DD0u, temp_t7_6);
                var_v1 = temp_t7_6 + 1;
                pp_st_u8(0x80149DD8u + (u32)temp_t7_6 * 1u, (u8)(s8)temp_v0_4);
                pp_st_s32(0x80149DD0u, var_v1);
            }
        temp_v0_5 = pp_ld_s32(0x80149B48u);
        if (pp_ld_s32(0x80153F60u) != temp_v0_5)
            {
                pp_st_s32(0x80153F60u, temp_v0_5);
                pp_st_u8(0x80149DD8u + (u32)var_v1 * 1u, 5);
                temp_t6_3 = var_v1 + 1;
                pp_st_s32(0x80149DD0u, temp_t6_3);
                sp170 = temp_v0;
                pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(0x80149DD8u + (u32)temp_t6_3 * 1u), pp_ai(0x80149B48u), pp_ai(4));
                var_v1 = pp_ld_s32(0x80149DD0u) + 4;
                pp_st_s32(0x80149DD0u, var_v1);
            }
        pp_st_u8(0x80149DD8u + (u32)var_v1 * 1u, 6);
        temp_t8 = var_v1 + 1;
        pp_st_u8(0x80149DD8u + (u32)temp_t8 * 1u, (u8)(s8)temp_v0);
        pp_st_s32(0x80149DD0u, temp_t8);
        temp_t6_4 = temp_t8 + 1;
        pp_st_s32(0x80149DD0u, temp_t6_4);
        sp170 = temp_v0;
        pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(0x80149DD8u + (u32)temp_t6_4 * 1u), pp_ai(arg0), pp_ai((u32)temp_v0));
        pp_st_s32(0x80149DD0u, pp_ld_s32(0x80149DD0u) + temp_v0);
        (s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
        return;
    }
}

PPRet pp_thunk_menu_input_process(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_menu_input_process(a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_menu_input_process = { "menu_input_process", 0x800B6BECu, "ii", 'v', 32, pp_thunk_menu_input_process, 'g' };
