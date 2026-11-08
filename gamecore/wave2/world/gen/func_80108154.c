/* wave-2 port (tools/port2/world/gen.py; transform port.py 1.1 (d2313233b2)).
 *   function : func_80108154   ROM addr : 0x80108154   size: 896 bytes
 *   source   : cloud/work/registered-heads/seeds/func_80108154/group.c (NOT byte-matched; accepted on ROM-vs-C oracle identity)
 * Hand fixes go in gamecore/wave2/world/overrides/func_80108154.c. */
#include "pp_rt.h"

s32 pp_func_80108154(u32 arg0);

/* func_80108154 @ 0x80108154: mechanically ported by port.py */
s32 pp_func_80108154(u32 arg0)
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
        (temp_t6 = (s32)(pp_ld_s32(((u32)((((u32)(((u32)(arg0))) + (u32)((44)) * 1u)))))));
        (sp80 = (s32)(temp_t6));
        if ((temp_t6 >= ((s32)(((s16)(pp_ld_u16(0x80151AD0u)))))))
            {
                pp_st_s32(((u32)((((u32)(((u32)(arg0))) + (u32)((40)) * 1u)))), 0);
                if ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((26)) * 1u))))))) != 1))
                    {
                        pp_st_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((26)) * 1u)))), ((s8)(1)));
                        pp_call_v(0x80094EC8u, "i", "Input_ApplyPadConfig", 1, pp_ai((u32)(arg0)));
                    }
            }
        else
            {
                (var_v0 = (s8)(((s8)((((pp_ld_s32(0x801174B4u) & 8)) != 0)))));
                if ((((s32)(var_v0)) == 0))
                    {
                        (temp_t8 = (s8)(((s8)((((s32)(pp_ld_s8(0x8015723Cu))) == 0)))));
                        (var_v0 = (s8)(temp_t8));
                        if ((((s32)(temp_t8)) == 0))
                            {
                                (var_v0 = (s8)(((s8)(0))));
                                if ((((f32)(((s32)(pp_ld_u8((((u32)(((u32)(0x80142740u))) + (u32)(((sp80 * 4))) * 1u))))))) <= 0x0.0p+0f))
                                    {
                                        (var_v0 = (s8)(((s8)(1))));
                                    }
                                if ((((s32)(var_v0)) == 0))
                                    {
                                        (var_v0 = (s8)(((s8)((((s32)(pp_ld_u8((((u32)(((u32)(0x80152907u))) + (u32)(((sp80 * 952))) * 1u))))) == 1)))));
                                    }
                            }
                    }
                if ((((s32)(var_v0)) != ((s32)(pp_ld_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((26)) * 1u)))))))))
                    {
                        pp_st_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((26)) * 1u)))), var_v0);
                        pp_call_v(0x80094EC8u, "i", "Input_ApplyPadConfig", 1, pp_ai((u32)(arg0)));
                    }
                if ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((26)) * 1u))))))) != 0))
                    {
                    }
                else
                    {
                        (temp_t9 = (s32)((sp80 * 4)));
                        (sp30 = (u32)(((u32)(((u32)(temp_t9) * 1u + (u32)(((u32)(0x80142740u))))))));
                        (sp34 = (s32)(temp_t9));
                        if ((((s32)(((s16)(pp_ld_u16(0x80151AD0u))))) == 1))
                            {
                                ((s32)pp_call_i(0x80007270u, "iii", "func_80007270", 3, pp_ai((u32)(0x801461D0u)), pp_ai((u32)(0)), pp_ai((u32)(1))));
                                (sp5C = (s32)(((s32)pp_call_i(0x800B4200u, "i", "slot_state_setup", 1, pp_ai((u32)(1))))));
                                ((s32)pp_call_i(0x800075E0u, "iii", "func_800075e0", 3, pp_ai((u32)(0x801461D0u)), pp_ai((u32)(0)), pp_ai((u32)(0))));
                            }
                        else
                            {
                                ((s32)pp_call_i(0x80007270u, "iii", "func_80007270", 3, pp_ai((u32)(0x801461D0u)), pp_ai((u32)(0)), pp_ai((u32)(1))));
                                (sp44 = (s32)(((s32)pp_call_i(0x800B4200u, "i", "slot_state_setup", 1, pp_ai((u32)(2))))));
                                ((s32)pp_call_i(0x800075E0u, "iii", "func_800075e0", 3, pp_ai((u32)(0x801461D0u)), pp_ai((u32)(0)), pp_ai((u32)(0))));
                            }
                        (sp8C = (s32)((((s32)pp_call_i(0x800BDDFCu, "i", "camera_shake_update", 1, pp_ai((u32)(56)))) + 1)));
                        (sp7F = (s8)(((s8)(((s32)pp_call_i(0x800B41C0u, "i", "object_byte9_set", 1, pp_ai((u32)(0))))))));
                        (sp88 = (s32)((((s32)pp_call_i(0x800BDDFCu, "i", "camera_shake_update", 1, pp_ai((u32)(58)))) + 1)));
                        ((s32)pp_call_i(0x800B41C0u, "i", "object_byte9_set", 1, pp_ai((u32)(((s32)(sp7F))))));
                        (temp_f0 = (f32)(pp_ld_f32(sp30)));
                        (var_v1 = (u32)(((u32)(((u32)(sp34) * 1u + (u32)(((u32)(0x80116188u))))))));
                        if ((temp_f0 < 0x1.8000000000000p+1f))
                            {
                                (var_v1 = (u32)(((u32)(((u32)(sp34) * 1u + (u32)(((u32)(0x80116188u))))))));
                                (temp_f4 = (f32)((((temp_f0 * 0x1.8000000000000p+7f)) / 0x1.8000000000000p+1f)));
                                if (((0) & 120))
                                    {
                                        if ((!(((0) & 120))))
                                            {
                                                (var_t8 = (s32)(((s32)((((u32)(pp_f2i_s32(((temp_f4 - 0x1.0000000000000p+31f))))) | 2147483648u)))));
                                            }
                                        else
                                            {
                                                goto block_21;
                                            }
                                    }
                                else
                                    {
                                        (var_t8 = (s32)(pp_f2i_s32(temp_f4)));
                                        if ((var_t8 < 0))
                                            {
block_21:
                                                (var_t8 = (s32)((-1)));
                                            }
                                    }
                                pp_st_s8(((u32)((((u32)(((u32)(var_v1))) + (u32)((3)) * 1u)))), ((s8)(var_t8)));
                            }
                        else
                            {
                                pp_st_s8(((u32)((((u32)(((u32)(var_v1))) + (u32)((3)) * 1u)))), ((s8)(192)));
                            }
                        (temp_t8_2 = (s32)((sp80 * 8)));
                        (temp_v0 = (s16)(((s16)((((sp8C * 7)) + ((sp88 * 2)))))));
                        pp_st_s16(((u32)((((u32)(((u32)(arg0))) + (u32)((14)) * 1u)))), ((s16)(((pp_ld_s32(((u32)((((u32)(((u32)(((((u32)(((u32)(((u32)(0x80115EA8u))) + (u32)(((((s32)(((s16)(pp_ld_u16(0x80151AD0u))))) << 5))) * 1u)) + (u32)(temp_t8_2) * 1u)))))) + (u32)(((-32))) * 1u))))) - (pp_div_s32(((s32)(temp_v0)), 2)))))));
                        pp_st_s16(((u32)((((u32)(((u32)(arg0))) + (u32)((20)) * 1u)))), temp_v0);
                        pp_st_s16(((u32)((((u32)(((u32)(arg0))) + (u32)((16)) * 1u)))), ((s16)(pp_ld_s32(((u32)((((u32)(((u32)(((((u32)(((u32)(((u32)(0x80115EA8u))) + (u32)(((((s32)(((s16)(pp_ld_u16(0x80151AD0u))))) << 5))) * 1u)) + (u32)(temp_t8_2) * 1u)))))) + (u32)(((-28))) * 1u))))))));
                        (sp30 = (u32)(var_v1));
                        pp_st_s16(((u32)((((u32)(((u32)(arg0))) + (u32)((22)) * 1u)))), ((s16)(((s32)pp_call_i(0x800B3F50u, "", "object_bytes_sum_global", 0)))));
                        pp_st_s16(((u32)((((u32)(((u32)(arg0))) + (u32)((18)) * 1u)))), ((s16)(100)));
                        pp_st_u32(((u32)((((u32)(((u32)(arg0))) + (u32)((4)) * 1u)))), var_v1);
                        pp_st_u8(((u32)((((u32)(((u32)(arg0))) + (u32)((24)) * 1u)))), ((u8)(pp_ld_u8(((u32)((((u32)(((u32)(var_v1))) + (u32)((3)) * 1u))))))));
                        pp_call_v(0x80094EC8u, "i", "Input_ApplyPadConfig", 1, pp_ai((u32)(arg0)));
                    }
            }
        return 1;
    }
}

PPRet pp_thunk_func_80108154(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_80108154((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_80108154 = { "func_80108154", 0x80108154u, "i", 'i', 32, pp_thunk_func_80108154, 'g' };
