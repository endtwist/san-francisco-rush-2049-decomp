/* GENERATED FILE — build output of tools/port2/loop/gen.py. DO NOT EDIT.
 *   function : func_800C813C
 *   ROM addr : 0x800C813C   size: 900 bytes   batch: wave2/loop
 *   source   : SFRush2049-decomp/src/blob/groups/codex_func_800C7200_2/group.c:func_800C813C (draft_c candidate, NOT byte-matched; sliced)
 *   generator: port.py 1.1 (c17a3b7533) via tools/port2 pre-pass
 * Bar: behavioural identity with the ROM (gamecore/wave2/loop/test.sh oracle).
 * Hand fixes go in gamecore/wave2/loop/overrides/func_800C813C.c. */
#include "pp_rt.h"

void pp_func_800C813C(void);

/* func_800C813C @ 0x800C813C: mechanically ported by port.py */
void pp_func_800C813C(void)
{
    {
        s32 sp9C;
        u32 sp94;
        u32 sp54;
        u32 sp50;
        s32 temp_t9;
        s8 var_v1;
        u32 temp_s6;
        u32 temp_t9_2;
        u32 temp_v0_3;
        u32 var_a2;
        u32 var_s0;
        u32 var_s2;
        u32 temp_s1;
        u32 temp_s3;
        u32 temp_s8;
        u32 temp_v0;
        u32 temp_v0_2;
        u32 temp_v0_4;
        u32 var_s8;
        pp_call_v(0x800A377Cu, "ii", "track_render_process", 2, pp_ai((u32)(0)), pp_ai((u32)(0)));
        if ((((s32)(pp_ld_s8(0x8011742Cu))) >= 2))
            {
                ({ u32 _t1 = 0x8011742Cu; pp_st_s8(_t1, (s8)((s32)pp_ld_s8(_t1) - (s32)(1))); });
                return;
            }
        (var_v1 = (s8)(pp_ld_s8(0x80117430u)));
        (sp9C = (s32)(0));
        (sp54 = (u32)(0x80117434u));
        do
            {
                if (((((((s32)(pp_ld_s8(0x8011742Cu))) != 0)) || ((((s32)(pp_ld_s8(sp54))) != 0))) || ((((((temp_s8 = (u32)(((u32)(((u32)(((sp9C * 772))) * 1u + (u32)(((u32)(0x80144030u)))))))), ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(temp_s8))) + (u32)((0)) * 1u))))))) != 0)))) && ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(temp_s8))) + (u32)((1)) * 1u))))))) != 0))) && ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(temp_s8))) + (u32)((6)) * 1u))))))) == 0))))))
                    {
                        pp_st_s8(sp54, ((s8)(1)));
                        if ((((s32)(var_v1)) != sp9C))
                            {
                                (var_s2 = (u32)(pp_ld_u32(((u32)((((u32)(((u32)(0x80144D68u))) + (u32)(((sp9C * 16))) * 1u)))))));
                                if ((var_s2 != ((u32)((((u32)(0)))))))
                                    {
                                        (var_s8 = (u32)(((u32)(((u32)(((sp9C * 772))) * 1u + (u32)(((u32)(0x80144030u))))))));
                                        pp_st_s8(0x80117430u, ((s8)(sp9C)));
loop_11:
                                        if ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(var_s8))) + (u32)((1)) * 1u))))))) != 0))
                                            {
                                                (temp_v0 = (u32)(pp_ld_u32(var_s2)));
                                                (temp_s6 = (u32)(pp_ld_u32(((u32)((((u32)(((u32)(temp_v0))) + (u32)((0)) * 1u)))))));
                                                if ((((s32)pp_call_i(0x800950ACu, "iii", "func_800950AC", 3, pp_ai((u32)(0x801211BCu)), pp_ai((u32)(((u32)(((u32)(temp_v0))) + (u32)(18) * 1u))), pp_ai((u32)(8)))) == 0))
                                                    {
                                                        if ((((s32)pp_call_i(0x800950ACu, "iii", "func_800950AC", 3, pp_ai((u32)(0x801211C8u)), pp_ai((u32)(((u32)(((u32)(pp_ld_u32(var_s2)))) + (u32)(53) * 1u))), pp_ai((u32)(1)))) == 0))
                                                            {
                                                                (sp94 = (u32)(temp_s6));
                                                                (sp50 = (u32)(var_s8));
                                                                pp_call_i(0x800C7EC8u, "i", "func_800C7EC8", 1, pp_ai((u32)(var_s2)));
                                                            }
                                                        else
                                                            {
                                                                (var_s0 = (u32)(pp_ld_u32(0x80152028u)));
                                                                if ((var_s0 != ((u32)((((u32)(0)))))))
                                                                    {
loop_16:
                                                                        (temp_v0_2 = (u32)(pp_ld_u32(var_s0)));
                                                                        if ((var_s2 == ((u32)(((u32)(pp_ld_s32(((u32)((((u32)(((u32)(temp_v0_2))) + (u32)((4)) * 1u)))))))))))
                                                                            {
                                                                            }
                                                                        else
                                                                            {
                                                                                (var_s0 = (u32)(pp_ld_u32(((u32)((((u32)(((u32)(temp_v0_2))) + (u32)((0)) * 1u)))))));
                                                                                if ((var_s0 == ((u32)((((u32)(0)))))))
                                                                                    {
                                                                                        goto block_19;
                                                                                    }
                                                                                goto loop_16;
                                                                            }
                                                                    }
                                                                else
                                                                    {
block_19:
                                                                        pp_call_v(0x800A2990u, "iii", "drone_set_catchup", 3, pp_ai((u32)(var_s2)), pp_ai((u32)(0)), pp_ai((u32)(88)));
                                                                        if ((pp_ld_u32(((u32)((((u32)(((u32)(pp_ld_u32(var_s2)))) + (u32)((72)) * 1u))))) == ((u32)((((u32)(0)))))))
                                                                            {
                                                                            }
                                                                        else
                                                                            {
                                                                                (temp_v0_3 = (u32)(pp_call_i(0x800C7200u, "", "func_800C7200", 0)));
                                                                                (temp_s1 = (u32)(pp_ld_u32(temp_v0_3)));
                                                                                ((s32)pp_call_i(0x80002790u, "iii", "func_80002790", 3, pp_ai((u32)(temp_s1)), pp_ai((u32)(0)), pp_ai((u32)(44))));
                                                                                pp_st_u32(((u32)((((u32)(((u32)(temp_s1))) + (u32)((4)) * 1u)))), var_s2);
                                                                                pp_st_s32(((u32)((((u32)(((u32)(pp_ld_u32(var_s2)))) + (u32)((8)) * 1u)))), ((s32)(2148092968u)));
                                                                                pp_st_s32(((u32)((((u32)(((u32)(pp_ld_u32(pp_ld_u32(((u32)((((u32)(((u32)(temp_s1))) + (u32)((4)) * 1u))))))))) + (u32)((12)) * 1u)))), ((s32)(2148092372u)));
                                                                                pp_st_s32(((u32)((((u32)(((u32)(temp_s1))) + (u32)((36)) * 1u)))), 0);
                                                                                (temp_t9_2 = (u32)(pp_ld_u32(((u32)((((u32)(((u32)(pp_ld_u32(var_s2)))) + (u32)((72)) * 1u)))))));
                                                                                pp_st_u32(((u32)((((u32)(((u32)(temp_s1))) + (u32)((40)) * 1u)))), temp_t9_2);
                                                                                (temp_s3 = (u32)(pp_ld_u32(temp_t9_2)));
                                                                                pp_st_s32(((u32)((((u32)(((u32)(temp_s3))) + (u32)((76)) * 1u)))), 0);
                                                                                if ((((((s32)pp_call_i(0x800C7110u, "iii", "draw_ui_element", 3, pp_ai((u32)(temp_v0_3)), pp_ai((u32)(0)), pp_ai((u32)(0)))) != 0)) && ((((s32)pp_call_i(0x800C7110u, "iii", "draw_ui_element", 3, pp_ai((u32)(temp_v0_3)), pp_ai((u32)(1)), pp_ai((u32)(0)))) == 0))))
                                                                                    {
                                                                                        pp_st_u32(temp_v0_3, (((u32)(0))));
                                                                                    }
                                                                                else
                                                                                    {
                                                                                        pp_st_s8(((u32)((((u32)(((u32)(temp_s1))) + (u32)((8)) * 1u)))), ((s8)(pp_ld_s8(((u32)((((u32)(((u32)(temp_s3))) + (u32)((6)) * 1u))))))));
                                                                                        pp_st_u8(((u32)((((u32)(((u32)(temp_s1))) + (u32)((9)) * 1u)))), ((u8)(pp_ld_u8(((u32)((((u32)(((u32)(temp_s3))) + (u32)((7)) * 1u))))))));
                                                                                        ((s32)pp_call_i(0x80007C68u, "iii", "func_80007c68", 3, pp_ai((u32)(((u32)(((u32)(temp_s1))) + (u32)(10) * 1u))), pp_ai((u32)(((u32)(((u32)(temp_s3))) + (u32)(22) * 1u))), pp_ai((u32)(13))));
                                                                                        pp_st_s32(((u32)((((u32)(((u32)(temp_s1))) + (u32)((24)) * 1u)))), ((s32)(pp_ld_s32(((u32)((((u32)(((u32)(temp_s3))) + (u32)((40)) * 1u))))))));
                                                                                        pp_st_s32(((u32)((((u32)(((u32)(temp_s1))) + (u32)((28)) * 1u)))), ((s32)(pp_ld_s32(((u32)((((u32)(((u32)(temp_s3))) + (u32)((44)) * 1u))))))));
                                                                                        pp_st_f32(((u32)((((u32)(((u32)(temp_s1))) + (u32)((32)) * 1u)))), ((f32)(pp_ld_f32(((u32)((((u32)(((u32)(temp_s3))) + (u32)((56)) * 1u))))))));
                                                                                        pp_call_v(0x800A25C0u, "i", "AdjustSteer", 1, pp_ai((u32)(var_s2)));
                                                                                        pp_st_u32(((u32)((((u32)(((u32)(temp_s1))) + (u32)((40)) * 1u)))), ((u32)((((u32)(0))))));
                                                                                        (var_a2 = (u32)(pp_ld_u32(0x80152028u)));
                                                                                        if ((var_a2 != ((u32)((((u32)(0)))))))
                                                                                            {
loop_26:
                                                                                                (temp_v0_4 = (u32)(pp_ld_u32(var_a2)));
                                                                                                if ((!((pp_ld_f32(((u32)((((u32)(((u32)(temp_s1))) + (u32)((32)) * 1u))))) < pp_ld_f32(((u32)((((u32)(((u32)(temp_v0_4))) + (u32)((32)) * 1u)))))))))
                                                                                                    {
                                                                                                        (var_a2 = (u32)(pp_ld_u32(((u32)((((u32)(((u32)(temp_v0_4))) + (u32)((0)) * 1u)))))));
                                                                                                        if ((var_a2 != ((u32)((((u32)(0)))))))
                                                                                                            {
                                                                                                                goto loop_26;
                                                                                                            }
                                                                                                    }
                                                                                            }
                                                                                        pp_call_v(0x80091FBCu, "iii", "func_80091FBC", 3, pp_ai((u32)(0x80152028u)), pp_ai((u32)(temp_v0_3)), pp_ai((u32)(var_a2)));
                                                                                    }
                                                                            }
                                                                    }
                                                            }
                                                    }
                                                (var_s2 = (u32)(temp_s6));
                                                if ((temp_s6 != ((u32)((((u32)(0)))))))
                                                    {
                                                        goto loop_11;
                                                    }
                                            }
                                    }
                                (var_v1 = (s8)(((s8)((-1)))));
                                pp_st_s8(sp54, ((s8)(0)));
                            }
                    }
                (temp_t9 = (s32)((sp9C + 1)));
                (sp54 += (u32)(1) * 1u);
                (sp9C = (s32)(temp_t9));
            }
        while ((temp_t9 != 4));
        pp_st_s8(0x80117430u, var_v1);
        pp_st_s8(0x8011742Cu, ((s8)(0)));
    }
}

PPRet pp_thunk_func_800C813C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800C813C();
    return r;
}
const PPPortInfo pp_info_func_800C813C = { "func_800C813C", 0x800C813Cu, "", 'v', 32, pp_thunk_func_800C813C, 'g' };
