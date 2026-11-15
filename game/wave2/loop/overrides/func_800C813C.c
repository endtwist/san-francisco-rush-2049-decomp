/* OVERRIDE (hand fix of the chosen candidate) — wave2/loop.
 *   function : func_800C813C   ROM addr 0x800C813C   size 900 bytes
 *   source   : candidate 0 (SFRush2049-decomp codex_func_800C7200_2/group.c,
 *              draft_c, not byte-matched; port.py 1.1 c17a3b7533) with ONE fix,
 *              folded in from the integration override of docs/073 sec. 4.
 *   fix      : the candidate has no parameters ("" signature) and calls
 *              0x800A377C(0, 0). The ROM saves registers and jal's 0x800A377C
 *              at 0x800C816C without touching a0/a1 (800C813C addiu sp,-160 ..
 *              800C816C jal 0x800A377C; the delay slot is sdc1 f20): its
 *              caller's a0/a1 reach 0x800A377C, which homes both (0x800A37B0
 *              sw a0,0x1B0(sp); 0x800A37B4 sw a1,0x1B4(sp)) and branches on a1
 *              (0x800A3A44 lw t6,0x1B4(sp)). Every ROM caller sets them: ping()
 *              of race_state 0x800FBF88 (0, 1), countdown (0, 1), billboard
 *              (1, 0)/(0, 0), playgame_state_change (1, 0), RaceStateMachine
 *              (0, 0), input_aux_handler. Signature "ii", pass-through.
 *   fix 2    : (cleanup lane C1, docs/122) the slot insert func_80091FBC gets the track-list
 *              STRUCT 0x80152020 (ROM 0x800C8408 move a0, s7; s7 = 0x80152020 from 0x800C81B0),
 *              which it reads at +0 / +1 (flags) and +8 (head); the candidate passed the head
 *              address 0x80152028, so the insert read the wrong flags and linked the slot into
 *              0x80152030. Shown by the designed lines of test/cases_gate_harvest_c1a.txt
 *              ("slot allocated, filled, inserted": FAIL before, PASS after).
 *   validation: gamecore/wave2/loop/test.sh — the batch's capture cases plus the
 *              designed a0/a1 lines of test/cases_designed.txt (every caller
 *              pattern on 6 dumps + bounded differentials stopping at the
 *              0x800A377C call), shared driver (docs/059), ROM-vs-C.
 * Bar: behavioural identity with the ROM (gamecore/wave2/loop/test.sh oracle). */
#include "pp_rt.h"

void pp_func_800C813C(u32 a0, u32 a1);

/* func_800C813C @ 0x800C813C: mechanically ported by port.py */
void pp_func_800C813C(u32 a0, u32 a1)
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
        pp_call_v(0x800A377Cu, "ii", "track_render_process", 2, pp_ai(a0), pp_ai(a1));   /* ROM 0x800C816C: a0/a1 passed through untouched */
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
                                                                                        pp_call_v(0x80091FBCu, "iii", "func_80091FBC", 3, pp_ai((u32)(0x80152020u)), pp_ai((u32)(temp_v0_3)), pp_ai((u32)(var_a2)));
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
    PPRet r; memset(&r, 0, sizeof r);
    pp_func_800C813C(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800C813C = { "func_800C813C", 0x800C813Cu, "ii", 'v', 32, pp_thunk_func_800C813C, 'o' };
