/* wave-2 port (tools/port2/world/gen.py; transform port.py 1.1 (d2313233b2)).
 *   function : func_8010B7FC   ROM addr : 0x8010B7FC   size: 460 bytes
 *   source   : cloud/work/ipa-groups/codex_heads_A2/group.c (NOT byte-matched; accepted on ROM-vs-C oracle identity)
 * Hand fixes go in gamecore/wave2/world/overrides/func_8010B7FC.c. */
#include "pp_rt.h"

s32 pp_func_8010B7FC(u32 arg0);

/* func_8010B7FC @ 0x8010B7FC: mechanically ported by port.py */
s32 pp_func_8010B7FC(u32 arg0)
{
    {
        s16 temp_s6;
        s32 var_s4;
        s32 var_a0;
        s32 var_s1;
        s32 var_s2;
        s8 var_v1;
        u32 temp_s0;
        (var_v1 = (s8)(pp_ld_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((26)) * 1u)))))));
        if ((((s32)(var_v1)) != 0))
            {
                pp_st_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((26)) * 1u)))), ((s8)(0)));
                pp_call_v(0x80094EC8u, "i", "Input_ApplyPadConfig", 1, pp_ai((u32)(arg0)));
                (var_v1 = (s8)(pp_ld_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((26)) * 1u)))))));
            }
        if ((((s32)(var_v1)) != 0))
            {
            }
        else
            {
                pp_call_v(0x800B65B4u, "f", "render_helper", 1, pp_af(((f32)(0))));
                ((s32)pp_call_i(0x80007270u, "iii", "func_80007270", 3, pp_ai((u32)(0x801461D0u)), pp_ai((u32)(0)), pp_ai((u32)(1))));
                ((s8)pp_call_i(0x800B4200u, "i", "slot_state_setup", 1, pp_ai((u32)(13))));
                ((s32)pp_call_i(0x800075E0u, "iii", "func_800075e0", 3, pp_ai((u32)(0x801461D0u)), pp_ai((u32)(0)), pp_ai((u32)(0))));
                (temp_s6 = (s16)(pp_ld_s16(0x80117280u)));
                (var_s4 = (s32)((((((s32)pp_call_i(0x800B3F50u, "", "object_bytes_sum_global", 0)) * 2)) + ((s32)(pp_ld_s16(0x80117282u))))));
                ((s32)pp_call_i(0x80007270u, "iii", "func_80007270", 3, pp_ai((u32)(0x801461D0u)), pp_ai((u32)(0)), pp_ai((u32)(1))));
                ((s8)pp_call_i(0x800B4200u, "i", "slot_state_setup", 1, pp_ai((u32)(10))));
                ((s32)pp_call_i(0x800075E0u, "iii", "func_800075e0", 3, pp_ai((u32)(0x801461D0u)), pp_ai((u32)(0)), pp_ai((u32)(0))));
                (var_s1 = (s32)(0));
                (var_s2 = (s32)(0));
                do
                    {
                        (var_a0 = (s32)(1));
                        if ((var_s1 == pp_ld_s32(0x80149D98u)))
                            {
                                (var_a0 = (s32)(22));
                            }
                        pp_call_v(0x800B74A0u, "i", "dispatch_handler", 1, pp_ai((u32)(var_a0)));
                        (temp_s0 = (u32)(pp_ld_u32(((u32)((((u32)(((u32)(((((pp_ld_s32(0x8017A4F0u) + ((((s32)(pp_ld_u16(((u32)((((u32)(((u32)(pp_ld_u32(0x8017A4ECu)))) + (u32)((112)) * 1u))))))) * 4))) + var_s2)))))) + (u32)((4)) * 1u)))))));
                        pp_call_v(0x800B71D4u, "iii", "state_utility", 3, pp_ai((u32)(((s16)(((((u32)(temp_s6)) - ((((u32)(((s32)pp_call_i(0x800B3FA4u, "ii", "object_manager_update", 2, pp_ai((u32)(temp_s0)), pp_ai((u32)((-1))))))) >> 1)))))))), pp_ai((u32)(((s16)(((s32)(var_s4)))))), pp_ai((u32)(temp_s0)));
                        (var_s1 = (s32)((s32)var_s1 + (s32)(1)));
                        (var_s2 = (s32)((s32)var_s2 + (s32)(4)));
                        (var_s4 = (s32)((s32)var_s4 + (s32)(((s32)pp_call_i(0x800B3F50u, "", "object_bytes_sum_global", 0)))));
                    }
                while ((var_s1 != 8));
                pp_call_v(0x800B65B4u, "f", "render_helper", 1, pp_af((-0x1.0000000000000p+0f)));
            }
        return 1;
    }
}

PPRet pp_thunk_func_8010B7FC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_8010B7FC((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_8010B7FC = { "func_8010B7FC", 0x8010B7FCu, "i", 'i', 32, pp_thunk_func_8010B7FC, 'g' };
