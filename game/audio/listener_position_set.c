/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : listener_position_set
 *   ROM addr : 0x800B2D20   size: 216 bytes   image: game (0x80086A50)
 *   subsystem: objects
 *   source   : SFRush2049-decomp/src/blob/listener_position_set.c (byte-matched; lock src/blob/listener_position_set.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/listener_position_set.c (see docs/058). */
#include "pp_rt.h"

void pp_listener_position_set(s32 arg0);

/* listener_position_set @ 0x800B2D20: mechanically ported by port.py */
void pp_listener_position_set(s32 arg0)
{
    {
        s32 var_s0;
        s32 var_s1;
        s32 new_var;
        (var_s0 = (s32)(pp_ld_s32(0x801525ECu)));
        (var_s1 = (s32)(0));
        if (((((s32)(pp_ld_u16(0x8015267Cu)))) > 0))
            {
                do
                    {
                        if ((arg0 == ((s32)(pp_ld_u16((((u32)((((u32)((((u32)(var_s0)))) + (u32)(0) * 1u))))))))))
                            {
                                ((s32)pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai((u32)((((pp_ld_s32(0x801497F8u) + ((((s32)(pp_ld_u16((((u32)((((u32)((((u32)(var_s0)))) + (u32)(2) * 1u)))))))) * 24)))) + ((new_var = (s32)(4)))))), pp_ai((u32)(((u32)((var_s0 + new_var))))), pp_ai((u32)(18))));
                                ((s32)pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai((u32)((((((s32)(pp_ld_u16((((u32)((((u32)((((u32)(var_s0)))) + (u32)(22) * 1u)))))))) * 8)) + pp_ld_s32(0x8015201Cu)))), pp_ai((u32)(((u32)((var_s0 + 24))))), pp_ai((u32)(8))));
                            }
                        (var_s1 = (s32)((s32)var_s1 + (s32)(1)));
                        (var_s0 = (s32)((s32)var_s0 + (s32)(32)));
                    }
                while ((var_s1 < (((s32)(pp_ld_u16(0x8015267Cu))))));
            }
    }
}

PPRet pp_thunk_listener_position_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_listener_position_set((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_listener_position_set = { "listener_position_set", 0x800B2D20u, "i", 'v', 32, pp_thunk_listener_position_set, 'g' };
