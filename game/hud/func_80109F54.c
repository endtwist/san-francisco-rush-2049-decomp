/* wave-2 hand fix (gamecore/wave2/world/overrides) — forked from gen/func_80109F54.c.
 *   function : func_80109F54   ROM addr : 0x80109F54   size: 1504 bytes
 *   source   : cloud/work/registered-heads/seeds/func_80109F54/group.c (NOT byte-matched), one fix:
 *   reason   : the 80-byte record the map-marker position reads its floats from. ROM
 *              0x8010A170/0x8010A1D0: v0 = 0x80151CE8; idx = lh 4(v0) (= 0x80151CEC);
 *              a0 = v0 + idx*80; lwc1 0xC(a0) (x) and, at 0x8010A248, lwc1 0x14(a0) (z).
 *              The candidate based the record at 0x80151CEC + idx*80, i.e. read +0x10 / +0x18
 *              of the record, 4 bytes too far. Evidence: harvest misc (docs/080 sec. 6) real
 *              entry captures in circuit / ghost / race1p races: REF stores the marker at
 *              arg0+14/+16 = 0x011D/0x0078, the candidate 0x012D/0x0060
 *              (dumps/harvest10/misc/findings.txt). Only change: that base address (both branches).
 * Bar: behavioural identity with the ROM (gamecore/wave2/world/test.sh oracle). */
#include "pp_rt.h"

s32 pp_func_80109F54(u32 arg0);

/* func_80109F54 @ 0x80109F54: mechanically ported by port.py */
s32 pp_func_80109F54(u32 arg0)
{
    {
        s32 unksp82;
        s32 unksp86;
        s32 sp84;
        s32 sp80;
        s32 sp44;
        s32 sp2C;
        s16 temp_a2_2;
        s32 temp_a0;
        s32 temp_a0_2;
        s32 temp_a1;
        s32 temp_a2;
        s32 temp_f6;
        s32 temp_t2;
        s32 temp_t7_2;
        s32 temp_t7_3;
        s32 var_t4;
        s32 var_v1_2;
        s8 temp_t7;
        s8 var_v0;
        s8 var_v0_2;
        s8 var_v1;
        s8 var_v1_3;
        u32 temp_a0_3;
        u32 var_a0;
        (var_v0 = (s8)(((s8)((((((s32)(((s16)(pp_ld_u16(0x80151AD0u))))) < 5)) ^ 1)))));
        if ((((s32)(var_v0)) == 0))
            {
                (temp_t7 = (s8)(((s8)((((((s32)(pp_ld_s8(0x80152014u))) < 2)) ^ 1)))));
                (var_v0 = (s8)(temp_t7));
                if ((((s32)(temp_t7)) == 0))
                    {
                        (var_v0 = (s8)(((s8)((pp_ld_s32(0x8014A110u) == 6)))));
                        if ((((s32)(var_v0)) == 0))
                            {
                                (var_v0 = (s8)(((s8)((pp_ld_s32(0x8014A110u) == 4)))));
                                if ((((s32)(var_v0)) == 0))
                                    {
                                        (var_v0 = (s8)(((s8)((pp_ld_s32(0x8014A110u) == 5)))));
                                        if ((((s32)(var_v0)) == 0))
                                            {
                                                (var_v0 = (s8)(((s8)((((s32)(pp_ld_s8(0x80156BDCu))) == 0)))));
                                            }
                                    }
                            }
                    }
            }
        (var_v1 = (s8)(pp_ld_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((26)) * 1u)))))));
        if ((((s32)(var_v0)) != ((s32)(var_v1))))
            {
                pp_st_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((26)) * 1u)))), var_v0);
                pp_call_v(0x80094EC8u, "i", "Input_ApplyPadConfig", 1, pp_ai((u32)(arg0)));
                (var_v1 = (s8)(pp_ld_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((26)) * 1u)))))));
            }
        if ((((s32)(var_v1)) != 0))
            {
            }
        else
            {
                (temp_a2 = (s32)((((s32)(pp_ld_s16(((u32)((((u32)(((u32)((((u32)(2148796340u)))))) + (u32)((0)) * 1u))))))) - ((s32)(pp_ld_s16(((u32)((((u32)(((u32)((0x801407D4u)))) + (u32)((0)) * 1u))))))))));
                (temp_t2 = (s32)((((s32)(pp_ld_s16(((u32)((((u32)(((u32)((((u32)(2148796340u)))))) + (u32)((4)) * 1u))))))) - ((s32)(pp_ld_s16(((u32)((((u32)(((u32)((0x801407D4u)))) + (u32)((4)) * 1u))))))))));
                if ((temp_t2 < temp_a2))
                    {
                        (temp_a0 = (s32)((pp_ld_s32(0x801161C4u) - 8)));
                        (var_v1_2 = (s32)(temp_a0));
                        (var_t4 = (s32)(pp_div_s32(((s32)(((temp_t2 * temp_a0)))), temp_a2)));
                    }
                else
                    {
                        (temp_a0_2 = (s32)((pp_ld_s32(0x801161C4u) - 8)));
                        (var_t4 = (s32)(temp_a0_2));
                        (var_v1_2 = (s32)(pp_div_s32(((s32)(((temp_a2 * temp_a0_2)))), temp_t2)));
                    }
                (temp_a0_3 = (u32)(((u32)(((u32)(((((s32)(((s16)(pp_ld_u16(0x80151AD0u))))) * 8))) * 1u + (u32)(((u32)(0x801160A8u))))))));
                (temp_a1 = (s32)(pp_div_s32(pp_ld_s32(0x801161C4u), 2)));
                (temp_t7_2 = (s32)((((pp_ld_s32(((u32)((((u32)(((u32)(temp_a0_3))) + (u32)(((-8))) * 1u))))) + (((pp_div_s32(((s32)(((((pp_ld_s32(0x801161C4u) - var_v1_2)) - 8)))), 2)) + 4)))) - temp_a1)));
                (sp84 = (s32)(temp_t7_2));
                (sp80 = (s32)((((pp_ld_s32(((u32)((((u32)(((u32)(temp_a0_3))) + (u32)(((-4))) * 1u))))) + (((pp_div_s32(((s32)(((((pp_ld_s32(0x801161C4u) - var_t4)) - 8)))), 2)) + 4)))) - temp_a1)));
                if ((((s32)(pp_ld_s8(0x80140A04u))) != 0))
                    {
                        (var_a0 = (u32)(((u32)(((u32)((((u32)(((u32)(0x80151CE8u))) + (u32)(((((s32)(pp_ld_s16(0x80151CECu))) * 80))) * 1u))))))));
                        (sp84 = (s32)(pp_f2i_s32(((((f32)(temp_t7_2)) + ((((((pp_ld_f32(((u32)((((u32)(((u32)(var_a0))) + (u32)((12)) * 1u))))) - ((f32)(pp_ld_s16(((u32)((((u32)(((u32)((0x801407D4u)))) + (u32)((0)) * 1u))))))))) * ((f32)(var_v1_2)))) / ((f32)(temp_a2)))))))));
                    }
                else
                    {
                        (var_a0 = (u32)(((u32)(((u32)((((u32)(((u32)(0x80151CE8u))) + (u32)(((((s32)(pp_ld_s16(0x80151CECu))) * 80))) * 1u))))))));
                        (sp84 = (s32)(pp_f2i_s32(((((f32)(sp84)) + ((((f32)(((var_v1_2 - 1)))) - ((((((pp_ld_f32(((u32)((((u32)(((u32)(var_a0))) + (u32)((12)) * 1u))))) - ((f32)(pp_ld_s16(((u32)((((u32)(((u32)((0x801407D4u)))) + (u32)((0)) * 1u))))))))) * ((f32)(var_v1_2)))) / ((f32)(temp_a2)))))))))));
                    }
                (temp_f6 = (s32)(pp_f2i_s32(((((f32)(sp80)) + ((((((pp_ld_f32(((u32)((((u32)(((u32)(var_a0))) + (u32)((20)) * 1u))))) - ((f32)(pp_ld_s16(((u32)((((u32)(((u32)((0x801407D4u)))) + (u32)((4)) * 1u))))))))) * ((f32)(var_t4)))) / ((f32)(temp_t2)))))))));
                (sp80 = (s32)(temp_f6));
                (temp_t7_3 = (s32)(pp_div_s32(((s32)(((s16)(pp_ld_s16(((u32)((((u32)(((u32)(arg0))) + (u32)((20)) * 1u))))))))), 2)));
                pp_st_s16(((u32)((((u32)(((u32)(arg0))) + (u32)((14)) * 1u)))), ((s16)(((sp84 - temp_t7_3)))));
                pp_st_s16(((u32)((((u32)(((u32)(arg0))) + (u32)((16)) * 1u)))), ((s16)(((temp_f6 - temp_t7_3)))));
                (var_v0_2 = (s8)(((s8)((pp_ld_s32(0x8014A110u) == 1)))));
                if ((((s32)(var_v0_2)) == 0))
                    {
                        (var_v0_2 = (s8)(((s8)((((((s32)(pp_ld_s8(0x80152014u))) < 2)) ^ 1)))));
                        if ((((s32)(var_v0_2)) == 0))
                            {
                                (var_v0_2 = (s8)(((s8)((((pp_ld_s32(0x801174B4u) & 8)) != 0)))));
                            }
                    }
                (var_v1_3 = (s8)(pp_ld_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((26)) * 1u)))))));
                if ((((s32)(var_v0_2)) != ((s32)(var_v1_3))))
                    {
                        pp_st_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((26)) * 1u)))), var_v0_2);
                        pp_call_v(0x80094EC8u, "i", "Input_ApplyPadConfig", 1, pp_ai((u32)(arg0)));
                        (var_v1_3 = (s8)(pp_ld_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((26)) * 1u)))))));
                    }
                if ((((s32)(var_v1_3)) != 0))
                    {
                        if ((((pp_ld_s32(0x8014A110u) != 1)) && (!((pp_ld_s32(0x801174B4u) & 8)))))
                            {
                                if ((((s32)(((s16)(pp_ld_u16(0x80151AD0u))))) < 4))
                                    {
                                        ((s32)pp_call_i(0x80007270u, "iii", "func_80007270", 3, pp_ai((u32)(0x801461D0u)), pp_ai((u32)(0)), pp_ai((u32)(1))));
                                        (sp44 = (s32)(((s32)pp_call_i(0x800B4200u, "i", "slot_state_setup", 1, pp_ai((u32)(6))))));
                                        ((s32)pp_call_i(0x800075E0u, "iii", "func_800075e0", 3, pp_ai((u32)(0x801461D0u)), pp_ai((u32)(0)), pp_ai((u32)(0))));
                                    }
                                else
                                    {
                                        ((s32)pp_call_i(0x80007270u, "iii", "func_80007270", 3, pp_ai((u32)(0x801461D0u)), pp_ai((u32)(0)), pp_ai((u32)(1))));
                                        (sp2C = (s32)(((s32)pp_call_i(0x800B4200u, "i", "slot_state_setup", 1, pp_ai((u32)(7))))));
                                        ((s32)pp_call_i(0x800075E0u, "iii", "func_800075e0", 3, pp_ai((u32)(0x801461D0u)), pp_ai((u32)(0)), pp_ai((u32)(0))));
                                    }
                                pp_call_v(0x800B65B4u, "f", "render_helper", 1, pp_af(((f32)(0))));
                                pp_st_s32(0x80118E24u, 1);
                                pp_st_s32(0x80118E24u, 1);
                                pp_call_v(0x800B74A0u, "i", "dispatch_handler", 1, pp_ai((u32)(0)));
                                pp_call_v(0x800BE9E8u, "iiii", "music_tempo_adjust", 4, pp_ai((u32)(((s32)(((s16)(((sp84 + 1)))))))), pp_ai((u32)(((s32)(((s16)(((sp80 + 1)))))))), pp_ai((u32)(0x80120E48u)), pp_ai((u32)(((s32)(pp_ld_s8(0x80152014u))))));
                                pp_call_v(0x800B74A0u, "i", "dispatch_handler", 1, pp_ai((u32)(11)));
                                pp_call_v(0x800BE9E8u, "iiii", "music_tempo_adjust", 4, pp_ai((u32)(unksp86)), pp_ai((u32)(unksp82)), pp_ai((u32)(0x80120E4Cu)), pp_ai((u32)(((s32)(pp_ld_s8(0x80152014u))))));
                                pp_st_s32(0x80118E24u, 3);
                                pp_st_s32(0x80118E24u, 0);
                                pp_call_v(0x800B65B4u, "f", "render_helper", 1, pp_af(((f32)(3212836864u))));
                            }
                    }
                else
                    {
                        if ((((s32)(pp_ld_s8(0x80140A04u))) != 0))
                            {
                                pp_st_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((25)) * 1u)))), ((s8)(1)));
                            }
                        pp_st_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((24)) * 1u)))), ((s8)(128)));
                        if ((pp_ld_s32(0x801170FCu) == 0))
                            {
                                pp_st_s32(((u32)((((u32)(((u32)(arg0))) + (u32)((48)) * 1u)))), pp_f2i_s32(((((f32)(pp_ld_s32(((u32)((((u32)(((u32)(arg0))) + (u32)((48)) * 1u))))))) - ((pp_ld_f32(0x8002EB94u) * 0x1.f400000000000p+9f))))));
                            }
                        if ((pp_ld_s32(((u32)((((u32)(((u32)(arg0))) + (u32)((48)) * 1u))))) <= 0))
                            {
                                pp_st_s32(((u32)((((u32)(((u32)(arg0))) + (u32)((48)) * 1u)))), 100);
                                pp_st_u32(((u32)((((u32)(((u32)(arg0))) + (u32)((44)) * 1u)))), ((u32)((pp_rem_u32(((u32)(((pp_ld_u32(((u32)((((u32)(((u32)(arg0))) + (u32)((44)) * 1u))))) + ((u32)(1)))))), 5u)))));
                            }
                        (temp_a2_2 = (s16)(pp_ld_s16(((u32)((((u32)(((u32)(arg0))) + (u32)((20)) * 1u)))))));
                        pp_call_v(0x800FE5B0u, "iiii", "stat_race_update", 4, pp_ai((u32)(arg0)), pp_ai((u32)(pp_ld_u32(((u32)((((u32)(((u32)(arg0))) + (u32)((44)) * 1u))))))), pp_ai((u32)(((s32)(temp_a2_2)))), pp_ai((u32)(((s32)(temp_a2_2)))));
                    }
            }
        return 1;
    }
}

PPRet pp_thunk_func_80109F54(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_80109F54((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_80109F54 = { "func_80109F54", 0x80109F54u, "i", 'i', 32, pp_thunk_func_80109F54, 'g' };
