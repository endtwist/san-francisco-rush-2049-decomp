/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : tournament_unlock_check
 *   ROM addr : 0x800DC794   size: 248 bytes   image: game (0x80086A50)
 *   subsystem: frontend
 *   source   : SFRush2049-decomp/src/blob/tournament_unlock_check.c (byte-matched; lock src/blob/tournament_unlock_check.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/tournament_unlock_check.c (see docs/058). */
#include "pp_rt.h"

void pp_tournament_unlock_check(u32 arg0, u32 arg1, u32 arg2);

/* tournament_unlock_check @ 0x800DC794: mechanically ported by port.py */
void pp_tournament_unlock_check(u32 arg0, u32 arg1, u32 arg2)
{
    {
        s32 var_s1;
        u32 var_s0;
        pp_st_u8(((u32)((((u32)(((u32)(arg0))) + (u32)((2)) * 1u)))), ((u8)(pp_ld_u8(((u32)((((u32)(((u32)(arg1))) + (u32)((0)) * 1u))))))));
        (var_s0 = (u32)(arg0));
        pp_st_u8(((u32)((((u32)(((u32)(arg0))) + (u32)((3)) * 1u)))), ((u8)(pp_ld_u8(((u32)((((u32)(((u32)(arg1))) + (u32)((1)) * 1u))))))));
        (var_s1 = (s32)(0));
        pp_st_u8(((u32)((((u32)(((u32)(arg0))) + (u32)((4)) * 1u)))), ((u8)(pp_ld_u8(((u32)((((u32)(((u32)(arg1))) + (u32)((2)) * 1u))))))));
        pp_st_u8(((u32)((((u32)(((u32)(arg0))) + (u32)((5)) * 1u)))), ((u8)(pp_ld_u8(((u32)((((u32)(((u32)(arg1))) + (u32)((3)) * 1u))))))));
        pp_st_u8(((u32)((((u32)(((u32)(arg0))) + (u32)((6)) * 1u)))), ((u8)(pp_ld_u8(((u32)((((u32)(((u32)(arg2))) + (u32)((0)) * 1u))))))));
        pp_st_u8(((u32)((((u32)(((u32)(arg0))) + (u32)((7)) * 1u)))), ((u8)(pp_ld_u8(((u32)((((u32)(((u32)(arg2))) + (u32)((1)) * 1u))))))));
        pp_st_u8(((u32)((((u32)(((u32)(arg0))) + (u32)((8)) * 1u)))), ((u8)(pp_ld_u8(((u32)((((u32)(((u32)(arg2))) + (u32)((2)) * 1u))))))));
        pp_st_u8(((u32)((((u32)(((u32)(arg0))) + (u32)((9)) * 1u)))), ((u8)(pp_ld_u8(((u32)((((u32)(((u32)(arg2))) + (u32)((3)) * 1u))))))));
        do
            {
                if ((var_s1 == 8))
                    {
                        pp_st_u32(((u32)((((u32)(((u32)(pp_ld_u32(((u32)((((u32)(((u32)(var_s0))) + (u32)((12)) * 1u)))))))) + (u32)((4)) * 1u)))), ((u32)((((u32)(((u32)(arg0))) + (u32)(2) * 1u)))));
                        pp_st_u8(((u32)((((u32)(((u32)(pp_ld_u32(((u32)((((u32)(((u32)(var_s0))) + (u32)((12)) * 1u)))))))) + (u32)((24)) * 1u)))), ((u8)(pp_ld_u8(((u32)((((u32)(((u32)(arg1))) + (u32)((3)) * 1u))))))));
                    }
                else
                    {
                        pp_st_u32(((u32)((((u32)(((u32)(pp_ld_u32(((u32)((((u32)(((u32)(var_s0))) + (u32)((12)) * 1u)))))))) + (u32)((4)) * 1u)))), ((u32)((((u32)(((u32)(arg0))) + (u32)(6) * 1u)))));
                        pp_st_u8(((u32)((((u32)(((u32)(pp_ld_u32(((u32)((((u32)(((u32)(var_s0))) + (u32)((12)) * 1u)))))))) + (u32)((24)) * 1u)))), ((u8)(pp_ld_u8(((u32)((((u32)(((u32)(arg2))) + (u32)((3)) * 1u))))))));
                    }
                pp_call_v(0x80094EC8u, "i", "Input_ApplyPadConfig", 1, pp_ai((u32)(pp_ld_u32(((u32)((((u32)(((u32)(var_s0))) + (u32)((12)) * 1u))))))));
                (var_s1 = (s32)((s32)var_s1 + (s32)(4)));
                (var_s0 = (u32)(((u32)(((u32)(((u32)(var_s0))) + (u32)(4) * 1u)))));
            }
        while ((var_s1 != 20));
    }
}

PPRet pp_thunk_tournament_unlock_check(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_tournament_unlock_check((u32)a[0].v.i, (u32)a[1].v.i, (u32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_tournament_unlock_check = { "tournament_unlock_check", 0x800DC794u, "iii", 'v', 32, pp_thunk_tournament_unlock_check, 'g' };
