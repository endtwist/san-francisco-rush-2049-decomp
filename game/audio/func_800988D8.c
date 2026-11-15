/* GENERATED FILE — build output of tools/port2/loop/gen.py. DO NOT EDIT.
 *   function : func_800988D8
 *   ROM addr : 0x800988D8   size: 380 bytes   batch: wave2/loop
 *   source   : SFRush2049-decomp/src/blob/groups/entity_flag_check/group.c:func_800988D8 (draft_c candidate, NOT byte-matched; sliced)
 *   generator: port.py 1.1 (c17a3b7533) via tools/port2 pre-pass
 * Bar: behavioural identity with the ROM (gamecore/wave2/loop/test.sh oracle).
 * Hand fixes go in gamecore/wave2/loop/overrides/func_800988D8.c. */
#include "pp_rt.h"

void pp_func_800988D8(void);

/* func_800988D8 @ 0x800988D8: mechanically ported by port.py */
void pp_func_800988D8(void)
{
    {
        f32 temp_f0;
        f32 temp_f14;
        f32 var_f12;
        s32 temp_a0;
        s32 temp_s5;
        s32 temp_v0;
        s32 temp_v0_2;
        s32 var_s3;
        s32 var_v0;
        u8 temp_t7;
        u8 var_v0_2;
        (var_s3 = (s32)(pp_ld_s32(0x80149868u)));
        if ((var_s3 != 0))
            {
                do
                    {
                        (temp_s5 = (s32)(pp_ld_s32(((u32)((((u32)(((u32)(var_s3))) + (u32)((0)) * 1u)))))));
                        if ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(var_s3))) + (u32)((14)) * 1u))))))) == 0))
                            {
                                (temp_a0 = (s32)(pp_ld_s32(((u32)((((u32)(((u32)(var_s3))) + (u32)((56)) * 1u)))))));
                                if ((temp_a0 == (-1)))
                                    {
                                        (temp_f0 = (f32)(pp_ld_f32(((u32)((((u32)(((u32)(var_s3))) + (u32)((16)) * 1u)))))));
                                        (temp_f14 = (f32)((temp_f0 + pp_ld_f32(((u32)((((u32)(((u32)(var_s3))) + (u32)((20)) * 1u))))))));
                                        (var_f12 = (f32)(temp_f14));
                                        if ((pp_ld_f32(0x80152748u) < temp_f0))
                                            {
                                                (var_f12 = (f32)((temp_f14 - 0x1.c200000000000p+13f)));
                                            }
                                        (var_v0 = (s32)(0));
                                        if ((var_f12 < pp_ld_f32(0x80152748u)))
                                            {
                                                (var_v0 = (s32)(1));
                                            }
                                        if ((var_v0 != 0))
                                            {
                                                goto block_9;
                                            }
                                        goto block_10;
                                    }
block_10:
                                (temp_v0 = (s32)(((s32)pp_call_i(0x80091BA8u, "i", "func_80091BA8", 1, pp_ai((u32)(temp_a0))))));
                                if ((temp_v0 != 0))
                                    {
                                        if (((((pp_ld_s32(((u32)((((u32)(((u32)(temp_v0))) + (u32)((16)) * 1u))))) == 2)) && ((((s32)(pp_ld_u8(((u32)((((u32)(((u32)(temp_v0))) + (u32)((26)) * 1u))))))) == 0))) && ((((s32)pp_call_i(0x800987E8u, "i", "entity_state_check", 1, pp_ai((u32)(pp_ld_s32(((u32)((((u32)(((u32)(temp_v0))) + (u32)((60)) * 1u))))))))) == 0))))
                                            {
                                                pp_call_v(0x80095800u, "i", "audio_effect_setup", 1, pp_ai((u32)(temp_v0)));
                                                goto block_15;
                                            }
                                    }
                                else
                                    {
block_15:
                                        (var_v0_2 = (u8)(pp_ld_u8(((u32)((((u32)(((u32)(var_s3))) + (u32)((24)) * 1u)))))));
                                        if ((pp_ld_s32(((u32)((((u32)(((u32)((((var_s3 + ((((s32)(var_v0_2)) * 4)))))))) + (u32)((28)) * 1u))))) == (-1)))
                                            {
loop_16:
                                                (temp_t7 = (u8)(((u8)((((s32)(var_v0_2)) + 1)))));
                                                (var_v0_2 = (u8)(((u8)((((s32)(temp_t7)) & 255)))));
                                                pp_st_u8(((u32)((((u32)(((u32)(var_s3))) + (u32)((24)) * 1u)))), temp_t7);
                                                if ((((s32)(var_v0_2)) < 4))
                                                    {
                                                        if ((pp_ld_s32(((u32)((((u32)(((u32)((((var_s3 + ((((s32)(var_v0_2)) * 4)))))))) + (u32)((28)) * 1u))))) == (-1)))
                                                            {
                                                                goto loop_16;
                                                            }
                                                    }
                                            }
                                        if ((((s32)(var_v0_2)) >= 4))
                                            {
                                                pp_call_v(0x80098874u, "i", "entity_flag_check", 1, pp_ai((u32)(((u32)(var_s3)))));
                                            }
                                        else
                                            {
                                                pp_st_u8(((u32)((((u32)(((u32)(var_s3))) + (u32)((24)) * 1u)))), ((u8)(((((s32)(var_v0_2)) + 1)))));
                                                (temp_v0_2 = (s32)(((s32)pp_call_i(0x80092360u, "iiii", "entity_flags_apply", 4, pp_ai((u32)(pp_ld_s32(((u32)((((u32)(((u32)((((var_s3 + ((((s32)(var_v0_2)) * 4)))))))) + (u32)((28)) * 1u))))))), pp_ai((u32)(pp_ld_s32(((u32)((((u32)(((u32)(var_s3))) + (u32)((44)) * 1u))))))), pp_ai((u32)(pp_ld_s32(((u32)((((u32)(((u32)(var_s3))) + (u32)((48)) * 1u))))))), pp_ai((u32)(pp_ld_u8(((u32)((((u32)(((u32)(var_s3))) + (u32)((52)) * 1u)))))))))));
                                                pp_st_s32(((u32)((((u32)(((u32)(var_s3))) + (u32)((56)) * 1u)))), temp_v0_2);
                                                pp_st_s32(((u32)((((u32)(((u32)((((s32)pp_call_i(0x80091BA8u, "i", "func_80091BA8", 1, pp_ai((u32)(temp_v0_2)))))))) + (u32)((64)) * 1u)))), var_s3);
                                            }
                                    }
                            }
                        else
                            {
block_9:
                                pp_call_v(0x80091C04u, "i", "scheduler_recv", 1, pp_ai((u32)(pp_ld_s32(((u32)((((u32)(((u32)(var_s3))) + (u32)((56)) * 1u))))))));
                                pp_call_v(0x80098874u, "i", "entity_flag_check", 1, pp_ai((u32)(((u32)(var_s3)))));
                            }
                        (var_s3 = (s32)(temp_s5));
                    }
                while ((temp_s5 != 0));
            }
    }
}

PPRet pp_thunk_func_800988D8(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800988D8();
    return r;
}
const PPPortInfo pp_info_func_800988D8 = { "func_800988D8", 0x800988D8u, "", 'v', 32, pp_thunk_func_800988D8, 'g' };
