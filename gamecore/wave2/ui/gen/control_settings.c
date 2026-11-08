/* wave-2 ui (docs/040 A.2/B.4 behavioural identity; gamecore/wave2/ui/STATUS.md)
 *   function : control_settings
 *   ROM addr : 0x800DD4AC   size: 2552 bytes   image: game
 *   source   : SFRush2049-decomp/src/blob/groups/codex_control_settings_a4/group.c : control_settings (draft_c, whole)
 *   oracle   : PASS 8/8 differentials on gamecore/wave2/ui/test/cases.txt
 * Written by tools/port2/ui/choose.py from a tools/port/port.py transform (or a
 * hand override in gamecore/wave2/ui/overrides/). Do not edit: fix the override. */
#include "pp_rt.h"

static void pp_func_800DCD58(s32 arg0, s32 arg1);
static void pp_func_800DCCE0(s32 arg1, s32 arg2);
void pp_control_settings(s32 arg0, u32 arg1, u32 arg2, u32 arg3, u32 arg4);

static /* func_800DCD58 @ 0x800DCD58: mechanically ported by port.py */
void pp_func_800DCD58(s32 arg0, s32 arg1)
{
    {
        s32 temp_s0;
        u32 temp_s1;
        (temp_s1 = (u32)(((u32)(((u32)((((u32)(((((arg0 * 88)) + ((arg1 * 44))))) * 1u + (u32)((((u32)((0x80153FD8u)))))))))))));
        (temp_s0 = (s32)(pp_ld_s32((((u32)((((u32)((((u32)(temp_s1)))) + (u32)(32) * 1u))))))));
        if ((temp_s0 & 3072))
            {
                pp_call_v(0x800B5F88u, "i", "audio_doppler", 1, pp_ai((u32)(pp_ld_s32((((u32)((((u32)((((u32)(temp_s1)))) + (u32)(32) * 1u)))))))));
                pp_st_s8((((u32)((((u32)((((u32)(temp_s1)))) + (u32)(1) * 1u))))), ((s8)((!pp_ld_s8((((u32)((((u32)((((u32)(temp_s1)))) + (u32)(1) * 1u))))))))));
            }
        if ((pp_ld_s32((((u32)((((u32)((((u32)(temp_s1)))) + (u32)(32) * 1u)))))) & 2))
            {
                ((s32)pp_call_i(0x80092360u, "iiii", "entity_flags_apply", 4, pp_ai((u32)(37)), pp_ai((u32)(0)), pp_ai((u32)(1)), pp_ai((u32)(((u8)(0u))))));
                pp_st_s8((((u32)((((u32)((((u32)(temp_s1)))) + (u32)(0) * 1u))))), ((s8)(1)));
            }
    }
}

static /* func_800DCCE0 @ 0x800DCCE0: mechanically ported by port.py */
void pp_func_800DCCE0(s32 arg1, s32 arg2)
{
    {
        u32 p;
        s32 v;
        (p = (u32)(((u32)(((u32)((((u32)(0x80153FD8u)))) + (u32)((arg1 * 88)) * 1u)) + (u32)((arg2 * 44)) * 1u)));
        (v = (s32)(pp_ld_s32((((u32)((((u32)(p) + (u32)(32) * 1u))))))));
        if ((((v & 7)) != 0))
            {
                pp_call_v(0x800B5FC4u, "i", "resource_type_select", 1, pp_ai((u32)(v)));
                pp_st_u8(p, ((u8)(1)));
            }
    }
}

/* control_settings @ 0x800DD4AC: mechanically ported by port.py */
void pp_control_settings(s32 arg0, u32 arg1, u32 arg2, u32 arg3, u32 arg4)
{
    PP_FRAME(_fp, 1768);
    {
        s32 sp764;
        s32 sp5C;
        u32 sp58;
        s16 temp_a2;
        s16 temp_s0;
        s16 temp_v1;
        s32 temp_a0;
        s32 temp_t8;
        s32 temp_t9;
        s32 var_a1;
        s32 var_s0;
        s32 var_s4;
        u32 temp_v1_2;
        u32 var_s1;
        u32 var_s1_2;
        u32 var_s1_3;
        if ((((arg4 != ((u32)((((u32)(0))))))) && ((((s32)pp_call_i((u32)(arg4), "", "indirect", 0)) != 0))))
            {
                pp_call_v(0x800DD45Cu, "i", "func_800DD45C", 1, pp_ai((u32)(arg0)));
            }
        (temp_t8 = (s32)(((s32)((((u32)(((u32)(0x80153FD8u))) + (u32)((arg0 * 88)) * 1u))))));
        (sp5C = (s32)(temp_t8));
        (var_s1 = (u32)(((u32)((temp_t8 + 44)))));
        (var_s4 = (s32)(1));
loop_4:
        if ((pp_ld_s32(((u32)((((u32)(((u32)(var_s1))) + (u32)((20)) * 1u))))) == 0))
            {
                if ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(var_s1))) + (u32)((0)) * 1u))))))) == 0))
                    {
                        pp_st_s8(((u32)((((u32)(((u32)(var_s1))) + (u32)((0)) * 1u)))), ((s8)(1)));
                        pp_st_s8(arg3, ((s8)(1)));
                        pp_st_s8(arg2, ((s8)(0)));
                        pp_st_s8(arg1, ((s8)(0)));
                        goto block_58;
                    }
                (var_s4 = (s32)((s32)var_s4 - (s32)(1)));
                (var_s1 = (u32)(((u32)(((u32)(((u32)(var_s1))) - (u32)(44) * 1u)))));
                if ((var_s4 < 0))
                    {
                        goto block_8;
                    }
                goto loop_4;
            }
block_8:
        if ((var_s4 >= 0))
            {
                pp_st_s32(((u32)((((u32)(((u32)(var_s1))) + (u32)((32)) * 1u)))), ((s32)(pp_ld_s32(((u32)(2148886860u))))));
                pp_st_s32(((u32)((((u32)(((u32)(var_s1))) + (u32)((36)) * 1u)))), ((s32)(pp_ld_s32(((u32)(2148886852u))))));
                ((s32)pp_call_i(0x80007270u, "iii", "func_80007270", 3, pp_ai((u32)(2148819408u)), pp_ai((u32)(0)), pp_ai((u32)(1))));
                (sp58 = (u32)(var_s1));
                ((s32)pp_call_i(0x800B4200u, "i", "slot_state_setup", 1, pp_ai((u32)(11))));
                ((s32)pp_call_i(0x800075E0u, "iii", "func_800075e0", 3, pp_ai((u32)(2148819408u)), pp_ai((u32)(0)), pp_ai((u32)(0))));
                pp_call_v(0x800B74A0u, "i", "dispatch_handler", 1, pp_ai((u32)(1)));
                ((s32)pp_call_i(0x80007270u, "iii", "func_80007270", 3, pp_ai((u32)(2148819408u)), pp_ai((u32)(0)), pp_ai((u32)(1))));
                (sp58 = (u32)(var_s1));
                ((s32)pp_call_i(0x800B4200u, "i", "slot_state_setup", 1, pp_ai((u32)(11))));
                (var_s1_2 = (u32)(var_s1));
                ((s32)pp_call_i(0x800075E0u, "iii", "func_800075e0", 3, pp_ai((u32)(2148819408u)), pp_ai((u32)(0)), pp_ai((u32)(0))));
                pp_call_v(0x800B74A0u, "i", "dispatch_handler", 1, pp_ai((u32)(1)));
                ((s32)pp_call_i(0x80004990u, "iii", "func_80004990", 3, pp_ai((u32)((_fp + 0))), pp_ai((u32)(2148667488u)), pp_ai((u32)((arg0 + 1)))));
                (temp_s0 = (s16)(((s16)(((pp_div_s32(((s32)(((s16)(pp_ld_s16(((u32)((((u32)(((u32)(var_s1_2))) + (u32)((28)) * 1u))))))))), 2)) + ((s32)(pp_ld_s16(((u32)((((u32)(((u32)(var_s1_2))) + (u32)((24)) * 1u))))))))))));
                pp_call_v(0x800B71D4u, "iii", "state_utility", 3, pp_ai((u32)(((s16)(((((u32)(temp_s0)) - ((((u32)(((s32)pp_call_i(0x800B3FA4u, "ii", "object_manager_update", 2, pp_ai((u32)(((u32)((_fp + 0))))), pp_ai((u32)((-1))))))) >> 1)))))))), pp_ai((u32)(((s32)(pp_ld_s16(((u32)((((u32)(((u32)(var_s1_2))) + (u32)((26)) * 1u))))))))), pp_ai((u32)(((u32)((_fp + 0))))));
                (temp_t9 = (s32)(pp_ld_s32(((u32)((((u32)(((u32)(var_s1_2))) + (u32)((20)) * 1u)))))));
                switch (temp_t9)
                    {
                        case 1:
                            (sp58 = (u32)(var_s1_2));
                        pp_func_800DCD58(arg0, var_s4);
                        ((s32)pp_call_i(0x80007270u, "iii", "func_80007270", 3, pp_ai((u32)(2148819408u)), pp_ai((u32)(0)), pp_ai((u32)(1))));
                        (sp58 = (u32)(var_s1_2));
                        ((s32)pp_call_i(0x800B4200u, "i", "slot_state_setup", 1, pp_ai((u32)(11))));
                        ((s32)pp_call_i(0x800075E0u, "iii", "func_800075e0", 3, pp_ai((u32)(2148819408u)), pp_ai((u32)(0)), pp_ai((u32)(0))));
                        pp_call_v(0x800B74A0u, "i", "dispatch_handler", 1, pp_ai((u32)(1)));
                        pp_call_i(0x800BE6A4u, "ii", "func_800BE6A4", 2, pp_ai((u32)(((u32)((_fp + 76))))), pp_ai((u32)(((u32)(pp_ld_s32(((u32)((((u32)(((u32)(pp_ld_u32(((u32)((((u32)(((u32)((0x8017A4E4u)))) + (u32)((0)) * 1u)))))))) + (u32)((404)) * 1u))))))))));
                        pp_call_i(0x800BE4F0u, "ii", "func_800BE4F0", 2, pp_ai((u32)(((u32)((_fp + 76))))), pp_ai((u32)(((u32)(2148667504u)))));
                        pp_call_i(0x800BE4F0u, "ii", "func_800BE4F0", 2, pp_ai((u32)(((u32)((_fp + 76))))), pp_ai((u32)(((u32)(pp_ld_s32(((u32)((((u32)(((u32)(pp_ld_u32(((u32)((((u32)(((u32)((0x8017A4E4u)))) + (u32)((0)) * 1u)))))))) + (u32)((408)) * 1u))))))))));
                        (temp_a2 = (s16)(pp_ld_s16(((u32)((((u32)(((u32)(var_s1_2))) + (u32)((28)) * 1u)))))));
                        (temp_v1 = (s16)(((s16)((((s32)(pp_ld_s16(((u32)((((u32)(((u32)(var_s1_2))) + (u32)((30)) * 1u))))))) - 20)))));
                        pp_st_s32(((u32)((((u32)(((u32)((((u32)(2148634144u)))))) + (u32)((0)) * 1u)))), 1);
                        pp_st_s32(((u32)((((u32)(((u32)((((u32)(2148634144u)))))) + (u32)((4)) * 1u)))), 1);
                        pp_call_v(0x800BE078u, "iiiiiii", "camera_auto_follow", 7, pp_ai((u32)(((s16)((((pp_div_s32(((s32)(temp_a2)), 2)) + ((s32)(pp_ld_s16(((u32)((((u32)(((u32)(var_s1_2))) + (u32)((24)) * 1u))))))))))))), pp_ai((u32)(((s16)(((((pp_div_s32(((s32)(temp_v1)), 2)) + ((s32)(pp_ld_s16(((u32)((((u32)(((u32)(var_s1_2))) + (u32)((26)) * 1u)))))))) + 20)))))), pp_ai((u32)(temp_a2)), pp_ai((u32)(temp_v1)), pp_ai((u32)(((s16)((-1))))), pp_ai((u32)(((s16)(0)))), pp_ai((u32)(((u32)((_fp + 76))))));
                        pp_st_s32(((u32)((((u32)(((u32)((((u32)(2148634144u)))))) + (u32)((4)) * 1u)))), 3);
                        pp_st_s32(((u32)((((u32)(((u32)((((u32)(2148634144u)))))) + (u32)((0)) * 1u)))), 0);
                        ((s32)pp_call_i(0x80007270u, "iii", "func_80007270", 3, pp_ai((u32)(2148819408u)), pp_ai((u32)(0)), pp_ai((u32)(1))));
                        (sp58 = (u32)(var_s1_2));
                        ((s32)pp_call_i(0x800B4200u, "i", "slot_state_setup", 1, pp_ai((u32)(11))));
                        ((s32)pp_call_i(0x800075E0u, "iii", "func_800075e0", 3, pp_ai((u32)(2148819408u)), pp_ai((u32)(0)), pp_ai((u32)(0))));
                        break;
                        case 2:
                            if ((!((pp_ld_s32(0x801174B4u) & 2080636926))))
                                {
                                    (sp58 = (u32)(var_s1_2));
                                    pp_func_800DCD58(arg0, var_s4);
                                }
                            else
                                {
                                    pp_func_800DCCE0(arg0, var_s4);
                                }
                        (sp58 = (u32)(var_s1_2));
                        (sp764 = (s32)(var_s4));
                        pp_call_v(0x800DD0C0u, "ii", "func_800DD0C0", 2, pp_ai((u32)(arg0)), pp_ai((u32)(var_s4)));
                        break;
                        case 3:
                            (sp58 = (u32)(var_s1_2));
                        pp_func_800DCD58(arg0, var_s4);
                        if ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(var_s1_2))) + (u32)((16)) * 1u))))))) == 0))
                            {
                                (var_a1 = (s32)(pp_ld_s32(((u32)((((u32)(((u32)(pp_ld_u32(0x8017A4E4u)))) + (u32)((428)) * 1u)))))));
                            }
                        else
                            {
                                (var_a1 = (s32)(pp_ld_s32(((u32)((((u32)(((u32)(pp_ld_u32(((u32)((((u32)(((u32)((0x8017A4E4u)))) + (u32)((0)) * 1u)))))))) + (u32)((424)) * 1u)))))));
                            }
                        pp_call_i(0x800BE6A4u, "ii", "func_800BE6A4", 2, pp_ai((u32)(((u32)((_fp + 372))))), pp_ai((u32)(((u32)(var_a1)))));
                        pp_call_i(0x800BE4F0u, "ii", "func_800BE4F0", 2, pp_ai((u32)(((u32)((_fp + 372))))), pp_ai((u32)(((u32)(2148667508u)))));
                        pp_call_i(0x800BE4F0u, "ii", "func_800BE4F0", 2, pp_ai((u32)(((u32)((_fp + 372))))), pp_ai((u32)(((u32)(pp_ld_s32(((u32)((((u32)(((u32)(pp_ld_u32(((u32)((((u32)(((u32)((0x8017A4E4u)))) + (u32)((0)) * 1u)))))))) + (u32)((432)) * 1u))))))))));
                        (sp764 = (s32)(var_s4));
                        (sp58 = (u32)(var_s1_2));
                        pp_call_v(0x800DCDF4u, "iiiiii", "attract_video_handler", 6, pp_ai((u32)(pp_ld_s8(((u32)((((u32)(((u32)(var_s1_2))) + (u32)((1)) * 1u))))))), pp_ai((u32)(arg0)), pp_ai((u32)(var_s4)), pp_ai((u32)(((u32)((_fp + 372))))), pp_ai((u32)(pp_ld_s32(((((u32)(pp_ld_u32((0x8017A4E0u + 16 /*.unk10*/))))) + (u32)(pp_ld_u16(((u32)((((u32)(((u32)(pp_ld_u32((0x8017A4E0u + 12 /*.unkC*/))))) + (u32)((50)) * 1u)))))) * 4u)))), pp_ai((u32)(pp_ld_s32(((u32)((((u32)(((u32)(pp_ld_u32(0x8017A4E4u)))) + (u32)((944)) * 1u))))))));
                        break;
                        case 4:
                            pp_func_800DCCE0(arg0, var_s4);
                        pp_call_i(0x800BE6A4u, "ii", "func_800BE6A4", 2, pp_ai((u32)(((u32)((_fp + 700))))), pp_ai((u32)(((u32)(pp_ld_s32(((u32)((((u32)(((u32)(pp_ld_u32(((u32)((((u32)(((u32)((0x8017A4E4u)))) + (u32)((0)) * 1u)))))))) + (u32)((436)) * 1u))))))))));
                        pp_call_i(0x800BE4F0u, "ii", "func_800BE4F0", 2, pp_ai((u32)(((u32)((_fp + 700))))), pp_ai((u32)(((u32)(2148667512u)))));
                        pp_call_i(0x800BE4F0u, "ii", "func_800BE4F0", 2, pp_ai((u32)(((u32)((_fp + 700))))), pp_ai((u32)(((u32)(pp_ld_s32(((u32)((((u32)(((u32)(pp_ld_u32(((u32)((((u32)(((u32)((0x8017A4E4u)))) + (u32)((0)) * 1u)))))))) + (u32)((440)) * 1u))))))))));
                        (sp58 = (u32)(var_s1_2));
                        (sp764 = (s32)(var_s4));
                        pp_call_v(0x800DC88Cu, "iii", "attract_mode_handler", 3, pp_ai((u32)(arg0)), pp_ai((u32)(var_s4)), pp_ai((u32)(((u32)((_fp + 700))))));
                        break;
                        case 15:
                            pp_func_800DCCE0(arg0, var_s4);
                        pp_call_i(0x800BE6A4u, "ii", "func_800BE6A4", 2, pp_ai((u32)(((u32)((_fp + 972))))), pp_ai((u32)(((u32)(pp_ld_s32(((u32)((((u32)(((u32)(pp_ld_u32(((u32)((((u32)(((u32)((0x8017A4E4u)))) + (u32)((0)) * 1u)))))))) + (u32)((444)) * 1u))))))))));
                        pp_call_i(0x800BE4F0u, "ii", "func_800BE4F0", 2, pp_ai((u32)(((u32)((_fp + 972))))), pp_ai((u32)(((u32)(2148667528u)))));
                        pp_call_i(0x800BE4F0u, "ii", "func_800BE4F0", 2, pp_ai((u32)(((u32)((_fp + 972))))), pp_ai((u32)(((u32)(pp_ld_s32(((u32)((((u32)(((u32)(pp_ld_u32(((u32)((((u32)(((u32)((0x8017A4E4u)))) + (u32)((0)) * 1u)))))))) + (u32)((408)) * 1u))))))))));
                        (sp58 = (u32)(var_s1_2));
                        (sp764 = (s32)(var_s4));
                        pp_call_v(0x800DC88Cu, "iii", "attract_mode_handler", 3, pp_ai((u32)(arg0)), pp_ai((u32)(var_s4)), pp_ai((u32)(((u32)((_fp + 972))))));
                        break;
                        case 5:
                            case 7:
                                (sp58 = (u32)(var_s1_2));
                        pp_func_800DCD58(arg0, var_s4);
                        (sp764 = (s32)(var_s4));
                        pp_call_v(0x800DCDF4u, "iiiiii", "attract_video_handler", 6, pp_ai((u32)(pp_ld_s8(((u32)((((u32)(((u32)(var_s1_2))) + (u32)((1)) * 1u))))))), pp_ai((u32)(arg0)), pp_ai((u32)(var_s4)), pp_ai((u32)(pp_ld_u32(((u32)((((u32)(((u32)(pp_ld_u32(0x8017A4E4u)))) + (u32)((444)) * 1u))))))), pp_ai((u32)(pp_ld_s32(((((u32)(pp_ld_u32((0x8017A4E0u + 16 /*.unk10*/))))) + (u32)((((s32)(pp_ld_u16(((u32)((((u32)(((u32)(pp_ld_u32((0x8017A4E0u + 12 /*.unkC*/))))) + (u32)((52)) * 1u))))))) + 1)) * 4u)))), pp_ai((u32)(pp_ld_s32(((u32)((((u32)(((u32)(pp_ld_u32(0x8017A4E4u)))) + (u32)((944)) * 1u))))))));
                        break;
                        case 8:
                            (sp58 = (u32)(var_s1_2));
                        pp_func_800DCD58(arg0, var_s4);
                        (sp764 = (s32)(var_s4));
                        pp_call_v(0x800DCDF4u, "iiiiii", "attract_video_handler", 6, pp_ai((u32)(pp_ld_s8(((u32)((((u32)(((u32)(var_s1_2))) + (u32)((1)) * 1u))))))), pp_ai((u32)(arg0)), pp_ai((u32)(var_s4)), pp_ai((u32)(pp_ld_u32(((u32)((((u32)(((u32)(pp_ld_u32(0x8017A4E4u)))) + (u32)((448)) * 1u))))))), pp_ai((u32)(pp_ld_s32(((((u32)(pp_ld_u32((0x8017A4E0u + 16 /*.unk10*/))))) + (u32)((((s32)(pp_ld_u16(((u32)((((u32)(((u32)(pp_ld_u32((0x8017A4E0u + 12 /*.unkC*/))))) + (u32)((48)) * 1u))))))) + 0)) * 4u)))), pp_ai((u32)(pp_ld_s32(((((u32)(pp_ld_u32((0x8017A4E0u + 16 /*.unk10*/))))) + (u32)((((s32)(pp_ld_u16(((u32)((((u32)(((u32)(pp_ld_u32((0x8017A4E0u + 12 /*.unkC*/))))) + (u32)((48)) * 1u))))))) + 1)) * 4u)))));
                        break;
                        case 6:
                            (sp58 = (u32)(var_s1_2));
                        pp_func_800DCD58(arg0, var_s4);
                        pp_call_i(0x800BE6A4u, "ii", "func_800BE6A4", 2, pp_ai((u32)(((u32)((_fp + 1236))))), pp_ai((u32)(((u32)(pp_ld_s32(((u32)((((u32)(((u32)(pp_ld_u32(((u32)((((u32)(((u32)((0x8017A4E4u)))) + (u32)((0)) * 1u)))))))) + (u32)((452)) * 1u))))))))));
                        pp_call_i(0x800BE4F0u, "ii", "func_800BE4F0", 2, pp_ai((u32)(((u32)((_fp + 1236))))), pp_ai((u32)(((u32)(2148667516u)))));
                        pp_call_i(0x800BE4F0u, "ii", "func_800BE4F0", 2, pp_ai((u32)(((u32)((_fp + 1236))))), pp_ai((u32)(((u32)(pp_ld_s32(((u32)((((u32)(((u32)(pp_ld_u32(((u32)((((u32)(((u32)((0x8017A4E4u)))) + (u32)((0)) * 1u)))))))) + (u32)((456)) * 1u))))))))));
                        (sp58 = (u32)(var_s1_2));
                        (sp764 = (s32)(var_s4));
                        pp_call_v(0x800DC88Cu, "iii", "attract_mode_handler", 3, pp_ai((u32)(arg0)), pp_ai((u32)(var_s4)), pp_ai((u32)(((u32)((_fp + 1236))))));
                        break;
                        case 9:
                            pp_func_800DCCE0(arg0, var_s4);
                        pp_call_i(0x800BE6A4u, "ii", "func_800BE6A4", 2, pp_ai((u32)(((u32)((_fp + 1500))))), pp_ai((u32)(((u32)(pp_ld_s32(((u32)((((u32)(((u32)(pp_ld_u32(((u32)((((u32)(((u32)((0x8017A4E4u)))) + (u32)((0)) * 1u)))))))) + (u32)((460)) * 1u))))))))));
                        pp_call_i(0x800BE4F0u, "ii", "func_800BE4F0", 2, pp_ai((u32)(((u32)((_fp + 1500))))), pp_ai((u32)(((u32)(2148667520u)))));
                        pp_call_i(0x800BE4F0u, "ii", "func_800BE4F0", 2, pp_ai((u32)(((u32)((_fp + 1500))))), pp_ai((u32)(((u32)(pp_ld_s32(((u32)((((u32)(((u32)(pp_ld_u32(((u32)((((u32)(((u32)((0x8017A4E4u)))) + (u32)((0)) * 1u)))))))) + (u32)((440)) * 1u))))))))));
                        (sp58 = (u32)(var_s1_2));
                        (sp764 = (s32)(var_s4));
                        pp_call_v(0x800DC88Cu, "iii", "attract_mode_handler", 3, pp_ai((u32)(arg0)), pp_ai((u32)(var_s4)), pp_ai((u32)(((u32)((_fp + 1500))))));
                        break;
                        case 10:
                            (temp_a0 = (s32)(pp_ld_s32(((u32)((((u32)(((u32)(var_s1_2))) + (u32)((32)) * 1u)))))));
                        if ((temp_a0 & 2048))
                            {
                                pp_call_v(0x800B5F4Cu, "i", "audio_distance_atten", 1, pp_ai((u32)(temp_a0)));
                                if ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(var_s1_2))) + (u32)((1)) * 1u))))))) != 0))
                                    {
                                        pp_st_s8(((u32)((((u32)(((u32)(var_s1_2))) + (u32)((1)) * 1u)))), ((s8)(0)));
                                        pp_st_s8(((u32)((((u32)(((u32)(var_s1_2))) + (u32)((2)) * 1u)))), ((s8)(1)));
                                    }
                                else
                                    if ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(var_s1_2))) + (u32)((2)) * 1u))))))) != 0))
                                        {
                                            pp_st_s8(((u32)((((u32)(((u32)(var_s1_2))) + (u32)((2)) * 1u)))), ((s8)(0)));
                                        }
                                    else
                                        {
                                            pp_st_s8(((u32)((((u32)(((u32)(var_s1_2))) + (u32)((1)) * 1u)))), ((s8)(1)));
                                        }
                            }
                        if ((pp_ld_s32(((u32)((((u32)(((u32)(var_s1_2))) + (u32)((32)) * 1u))))) & 1024))
                            {
                                pp_call_v(0x800B5F4Cu, "i", "audio_distance_atten", 1, pp_ai((u32)(pp_ld_s32(((u32)((((u32)(((u32)(var_s1_2))) + (u32)((32)) * 1u))))))));
                                if ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(var_s1_2))) + (u32)((1)) * 1u))))))) != 0))
                                    {
                                        pp_st_s8(((u32)((((u32)(((u32)(var_s1_2))) + (u32)((1)) * 1u)))), ((s8)(0)));
                                    }
                                else
                                    if ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(var_s1_2))) + (u32)((2)) * 1u))))))) != 0))
                                        {
                                            pp_st_s8(((u32)((((u32)(((u32)(var_s1_2))) + (u32)((2)) * 1u)))), ((s8)(0)));
                                            pp_st_s8(((u32)((((u32)(((u32)(var_s1_2))) + (u32)((1)) * 1u)))), ((s8)(1)));
                                        }
                                    else
                                        {
                                            pp_st_s8(((u32)((((u32)(((u32)(var_s1_2))) + (u32)((2)) * 1u)))), ((s8)(1)));
                                        }
                            }
                        if ((pp_ld_s32(((u32)((((u32)(((u32)(var_s1_2))) + (u32)((32)) * 1u))))) & 2))
                            {
                                ((s32)pp_call_i(0x80092360u, "iiii", "frame_sync", 4, pp_ai((u32)(37)), pp_ai((u32)(0)), pp_ai((u32)(1)), pp_ai((u32)(0))));
                                pp_st_s8(((u32)((((u32)(((u32)(var_s1_2))) + (u32)((0)) * 1u)))), ((s8)(1)));
                            }
                        (temp_v1_2 = (u32)(((u32)((pp_ld_s32(((u32)((((u32)(((u32)((0x8017A4E0u)))) + (u32)((16)) * 1u))))) + ((((s32)(pp_ld_u16(((u32)((((u32)(((u32)(pp_ld_u32(((u32)((((u32)(((u32)((0x8017A4E0u)))) + (u32)((12)) * 1u)))))))) + (u32)((52)) * 1u))))))) * 4)))))));
                        (sp764 = (s32)(var_s4));
                        (sp58 = (u32)(var_s1_2));
                        pp_call_v(0x800DC99Cu, "iiiiiiii", "attract_demo_handler", 8, pp_ai((u32)(pp_ld_s8(((u32)((((u32)(((u32)(var_s1_2))) + (u32)((1)) * 1u))))))), pp_ai((u32)(arg0)), pp_ai((u32)(var_s4)), pp_ai((u32)(pp_ld_s8(((u32)((((u32)(((u32)(var_s1_2))) + (u32)((2)) * 1u))))))), pp_ai((u32)(pp_ld_s32(((u32)((((u32)(((u32)(pp_ld_u32(0x8017A4E4u)))) + (u32)((472)) * 1u))))))), pp_ai((u32)(pp_ld_s32(((u32)((((u32)(((u32)(pp_ld_u32(0x8017A4E4u)))) + (u32)((944)) * 1u))))))), pp_ai((u32)(pp_ld_s32(((u32)((((u32)(((u32)(temp_v1_2))) + (u32)((0)) * 1u))))))), pp_ai((u32)(pp_ld_s32(((u32)((((u32)(((u32)(temp_v1_2))) + (u32)((4)) * 1u))))))));
                        break;
                        case 11:
                            if ((((u32)(pp_ld_u32(((u32)((((u32)(((u32)(var_s1_2))) + (u32)((40)) * 1u))))))) < ((u32)(pp_ld_s32(0x8002EB64u)))))
                                {
                                    pp_st_s8(((u32)((((u32)(((u32)(var_s1_2))) + (u32)((0)) * 1u)))), ((s8)(1)));
                                }
                        (sp764 = (s32)(var_s4));
                        (sp58 = (u32)(var_s1_2));
                        pp_call_v(0x800DC88Cu, "iii", "attract_mode_handler", 3, pp_ai((u32)(arg0)), pp_ai((u32)(var_s4)), pp_ai((u32)(pp_ld_u32(((u32)((((u32)(((u32)(pp_ld_u32(0x8017A4E4u)))) + (u32)((476)) * 1u))))))));
                        break;
                        case 12:
                            if ((((u32)(pp_ld_u32(((u32)((((u32)(((u32)(var_s1_2))) + (u32)((40)) * 1u))))))) < ((u32)(pp_ld_s32(0x8002EB64u)))))
                                {
                                    pp_st_s8(((u32)((((u32)(((u32)(var_s1_2))) + (u32)((0)) * 1u)))), ((s8)(1)));
                                }
                        (sp764 = (s32)(var_s4));
                        (sp58 = (u32)(var_s1_2));
                        pp_call_v(0x800DC88Cu, "iii", "attract_mode_handler", 3, pp_ai((u32)(arg0)), pp_ai((u32)(var_s4)), pp_ai((u32)(pp_ld_u32(((u32)((((u32)(((u32)(pp_ld_u32(0x8017A4E4u)))) + (u32)((480)) * 1u))))))));
                        break;
                        case 13:
                            if ((((u32)(pp_ld_u32(((u32)((((u32)(((u32)(var_s1_2))) + (u32)((40)) * 1u))))))) < ((u32)(pp_ld_s32(0x8002EB64u)))))
                                {
                                    pp_st_s8(((u32)((((u32)(((u32)(var_s1_2))) + (u32)((0)) * 1u)))), ((s8)(1)));
                                }
                        (sp764 = (s32)(var_s4));
                        (sp58 = (u32)(var_s1_2));
                        pp_call_v(0x800DC88Cu, "iii", "attract_mode_handler", 3, pp_ai((u32)(arg0)), pp_ai((u32)(var_s4)), pp_ai((u32)(pp_ld_u32(((u32)((((u32)(((u32)(pp_ld_u32(0x8017A4E4u)))) + (u32)((484)) * 1u))))))));
                        break;
                        case 14:
                            pp_st_s8(((u32)((((u32)(((u32)(var_s1_2))) + (u32)((0)) * 1u)))), ((s8)(1)));
                        break;
                    }
                pp_st_s8(arg3, pp_ld_s8(((u32)((((u32)(((u32)(var_s1_2))) + (u32)((0)) * 1u))))));
                if ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(var_s1_2))) + (u32)((0)) * 1u))))))) != 0))
                    {
                        pp_st_s32(((u32)((((u32)(((u32)(var_s1_2))) + (u32)((20)) * 1u)))), 0);
                        pp_st_s8(arg1, pp_ld_s8(((u32)((((u32)(((u32)(var_s1_2))) + (u32)((1)) * 1u))))));
                        pp_st_s8(arg2, pp_ld_s8(((u32)((((u32)(((u32)(var_s1_2))) + (u32)((2)) * 1u))))));
block_58:
                        (var_s0 = (s32)(0));
                        (var_s1_3 = (u32)(((u32)((sp5C + ((var_s4 * 44)))))));
                        do
                            {
                                pp_call_v(0x800C9158u, "ii", "player_state_set", 2, pp_ai((u32)(var_s0)), pp_ai((u32)(((s32)(pp_ld_s8(((u32)((((u32)(((u32)(var_s1_3))) + (u32)((4)) * 1u))))))))));
                                pp_call_v(0x800C84C0u, "ii", "player_mode_set", 2, pp_ai((u32)(var_s0)), pp_ai((u32)(((s32)(pp_ld_s8(((u32)((((u32)(((u32)(var_s1_3))) + (u32)((8)) * 1u))))))))));
                                (var_s0 = (s32)((s32)var_s0 + (s32)(1)));
                                (var_s1_3 = (u32)(((u32)(((u32)(((u32)(var_s1_3))) + (u32)(1) * 1u)))));
                            }
                        while ((var_s0 != 4));
                        pp_call_v(0x800C997Cu, "", "process_inputs", 0);
                    }
            }
    }
}

PPRet pp_thunk_control_settings(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_control_settings((s32)a[0].v.i, (u32)a[1].v.i, (u32)a[2].v.i, (u32)a[3].v.i, (u32)a[4].v.i);
    return r;
}
const PPPortInfo pp_info_control_settings = { "control_settings", 0x800DD4ACu, "iiiii", 'v', 32, pp_thunk_control_settings, 'g' };
