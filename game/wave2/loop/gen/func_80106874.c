/* GENERATED FILE — build output of tools/port2/loop/gen.py. DO NOT EDIT.
 *   function : func_80106874
 *   ROM addr : 0x80106874   size: 712 bytes   batch: wave2/loop
 *   source   : SFRush2049-decomp/cloud/work/registered-heads/seeds/func_80106874/group.c:func_80106874 (attempt candidate, NOT byte-matched; sliced)
 *   generator: port.py 1.1 (c17a3b7533) via tools/port2 pre-pass
 * Bar: behavioural identity with the ROM (gamecore/wave2/loop/test.sh oracle).
 * Hand fixes go in gamecore/wave2/loop/overrides/func_80106874.c. */
#include "pp_rt.h"

s32 pp_func_80106874(s32 arg0);

/* func_80106874 @ 0x80106874: mechanically ported by port.py */
s32 pp_func_80106874(s32 arg0)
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
        ((s32)pp_call_i(0x80007270u, "iii", "func_80007270", 3, pp_ai((u32)(0x801461D0u)), pp_ai((u32)(0)), pp_ai((u32)(1))));
        ((s32)pp_call_i(0x800B4200u, "i", "slot_state_setup", 1, pp_ai((u32)(11))));
        ((s32)pp_call_i(0x800075E0u, "iii", "func_800075e0", 3, pp_ai((u32)(0x801461D0u)), pp_ai((u32)(0)), pp_ai((u32)(0))));
        (temp_v0 = (s32)(((s32)pp_call_i(0x800B3FA4u, "ii", "object_manager_update", 2, pp_ai((u32)(pp_ld_u32(((u32)((((u32)(((u32)(pp_ld_u32(0x8017A4E4u)))) + (u32)((904)) * 1u))))))), pp_ai((u32)((-1)))))));
        (var_s5 = (s32)(temp_v0));
        if ((((s32)(((s16)(pp_ld_u16(0x80151AD0u))))) >= 3))
            {
                (var_v1 = (s32)(160));
            }
        else
            {
                (var_a0 = (s32)(320));
                if ((((s32)(((s16)(pp_ld_u16(0x80151AD0u))))) >= 2))
                    {
                        (var_a0 = (s32)(240));
                    }
                (var_v1 = (s32)(var_a0));
            }
        if ((((var_v1 + 8)) < temp_v0))
            {
                ((s32)pp_call_i(0x80007270u, "iii", "func_80007270", 3, pp_ai((u32)(0x801461D0u)), pp_ai((u32)(0)), pp_ai((u32)(1))));
                ((s32)pp_call_i(0x800B4200u, "i", "slot_state_setup", 1, pp_ai((u32)(12))));
                ((s32)pp_call_i(0x800075E0u, "iii", "func_800075e0", 3, pp_ai((u32)(0x801461D0u)), pp_ai((u32)(0)), pp_ai((u32)(0))));
                (var_s5 = (s32)(((s32)pp_call_i(0x800B3FA4u, "ii", "object_manager_update", 2, pp_ai((u32)(pp_ld_u32(((u32)((((u32)(((u32)(pp_ld_u32(0x8017A4E4u)))) + (u32)((904)) * 1u))))))), pp_ai((u32)((-1)))))));
            }
        (var_t4 = (s16)(((s16)(pp_ld_u16(0x80151AD0u)))));
        (temp_s4 = (s32)(((s32)pp_call_i(0x800B3F50u, "", "object_bytes_sum_global", 0))));
        (var_s1 = (s32)(0));
        if ((((s32)(var_t4)) > 0))
            {
                (var_s2 = (u32)(0x80154350u));
                do
                    {
                        if (((((pp_ld_s32(0x801174B4u) & 2097152)) && ((pp_ld_s32(0x801170FCu) == 0))) && ((((s32)(pp_ld_u8((((u32)(((u32)(0x80144036u))) + (u32)(((((s32)(pp_ld_u8((((u32)(((u32)(0x8014A119u))) + (u32)(((var_s1 * 76))) * 1u))))) * 772))) * 1u))))) == 0))))
                            {
                                (temp_v1 = (s32)((var_s1 * 8)));
                                if ((pp_ld_s32(var_s2) == 0))
                                    {
                                        (temp_t0 = (u32)(((u32)(((u32)((((((s32)(var_t4)) << 5)) + temp_v1)) * 1u + (u32)(((u32)(0x80115FA8u))))))));
                                        (temp_v0_2 = (s32)(pp_ld_s32(((u32)((((u32)(((u32)(temp_t0))) + (u32)(((-32))) * 1u)))))));
                                        (temp_t1 = (s32)(pp_ld_s32(((u32)((((u32)(((u32)(temp_t0))) + (u32)(((-28))) * 1u)))))));
                                        (temp_t2 = (s32)(pp_div_s32(var_s5, 2)));
                                        (temp_s0 = (u32)(((u32)(((u32)(temp_v1) * 1u + (u32)(((u32)(0x80116198u))))))));
                                        (temp_t3 = (s32)(pp_div_s32(temp_s4, 2)));
                                        (temp_v0_3 = (s32)(((s32)pp_call_i(0x800B3B4Cu, "iiiiiiii", "ambient_sound_set", 8, pp_ai((u32)((((temp_v0_2 - temp_t2)) - 8))), pp_ai((u32)((((temp_t1 - temp_t3)) - 4))), pp_ai((u32)(((temp_t2 + temp_v0_2) + 8))), pp_ai((u32)(((temp_t3 + temp_t1) + 4))), pp_ai((u32)(255)), pp_ai((u32)(0)), pp_ai((u32)(var_s1)), pp_ai((u32)(1))))));
                                        pp_st_s32(var_s2, temp_v0_3);
                                        pp_call_v(0x800DC794u, "iii", "tournament_unlock_check", 3, pp_ai((u32)(temp_v0_3)), pp_ai((u32)(temp_s0)), pp_ai((u32)(((u32)(((u32)(temp_s0))) + (u32)(4) * 1u))));
                                        goto block_16;
                                    }
                            }
                        else
                            {
                                (temp_a0 = (s32)(pp_ld_s32(var_s2)));
                                if ((temp_a0 != 0))
                                    {
                                        pp_call_v(0x800DC720u, "i", "sound_handles_array_clear", 1, pp_ai((u32)(temp_a0)));
                                        pp_st_s32(var_s2, 0);
block_16:
                                        (var_t4 = (s16)(((s16)(pp_ld_u16(0x80151AD0u)))));
                                    }
                            }
                        (var_s1 = (s32)((s32)var_s1 + (s32)(1)));
                        (var_s2 = (u32)(((u32)(var_s2) + (u32)(1) * 4u)));
                    }
                while ((var_s1 < ((s32)(var_t4))));
            }
        (var_v0 = (s32)(1));
        if ((pp_ld_s32(0x801174B4u) & 4194304))
            {
                pp_st_s32(((u32)((((u32)(((u32)(arg0))) + (u32)((40)) * 1u)))), 0);
                if ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((26)) * 1u))))))) != 1))
                    {
                        pp_st_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((26)) * 1u)))), ((s8)(1)));
                        pp_call_v(0x80094EC8u, "i", "Input_ApplyPadConfig", 1, pp_ai((u32)(((u32)(arg0)))));
                    }
                (var_v0 = (s32)(0));
            }
        return var_v0;
    }
}

PPRet pp_thunk_func_80106874(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_80106874((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_80106874 = { "func_80106874", 0x80106874u, "i", 'i', 32, pp_thunk_func_80106874, 'g' };
