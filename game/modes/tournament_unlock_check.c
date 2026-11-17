/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : tournament_unlock_check
 *   ROM addr : 0x800DC794   size: 248 bytes   image: game (0x80086A50)
 *   subsystem: frontend
 *   source   : SFRush2049-decomp/src/blob/tournament_unlock_check.c (byte-matched; lock src/blob/tournament_unlock_check.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/modes/tournament_unlock_check.c (see docs/058). */
#include "pp_rt.h"

void pp_tournament_unlock_check(u32 arg0, u32 arg1, u32 arg2);

/* tournament_unlock_check @ 0x800DC794: mechanically ported by port.py */
void pp_tournament_unlock_check(u32 arg0, u32 arg1, u32 arg2)
{
    {
        s32 var_s1;
        u32 var_s0;
        pp_st_u8(arg0 + 2 * 1u, pp_ld_u8(arg1 + 0 * 1u));
        var_s0 = arg0;
        pp_st_u8(arg0 + 3 * 1u, pp_ld_u8(arg1 + 1 * 1u));
        var_s1 = 0;
        pp_st_u8(arg0 + 4 * 1u, pp_ld_u8(arg1 + 2 * 1u));
        pp_st_u8(arg0 + 5 * 1u, pp_ld_u8(arg1 + 3 * 1u));
        pp_st_u8(arg0 + 6 * 1u, pp_ld_u8(arg2 + 0 * 1u));
        pp_st_u8(arg0 + 7 * 1u, pp_ld_u8(arg2 + 1 * 1u));
        pp_st_u8(arg0 + 8 * 1u, pp_ld_u8(arg2 + 2 * 1u));
        pp_st_u8(arg0 + 9 * 1u, pp_ld_u8(arg2 + 3 * 1u));
        do
            {
                if (var_s1 == 8)
                    {
                        pp_st_u32(pp_ld_u32(var_s0 + 12 * 1u) + 4 * 1u, arg0 + 2 * 1u);
                        pp_st_u8(pp_ld_u32(var_s0 + 12 * 1u) + 24 * 1u, pp_ld_u8(arg1 + 3 * 1u));
                    }
                else
                    {
                        pp_st_u32(pp_ld_u32(var_s0 + 12 * 1u) + 4 * 1u, arg0 + 6 * 1u);
                        pp_st_u8(pp_ld_u32(var_s0 + 12 * 1u) + 24 * 1u, pp_ld_u8(arg2 + 3 * 1u));
                    }
                pp_call_v(0x80094EC8u, "i", "Input_ApplyPadConfig", 1, pp_ai(pp_ld_u32(var_s0 + 12 * 1u)));
                var_s1 = var_s1 + 4;
                var_s0 = var_s0 + 4 * 1u;
            }
        while (var_s1 != 20);
    }
}

PPRet pp_thunk_tournament_unlock_check(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_tournament_unlock_check(a[0].v.i, a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_tournament_unlock_check = { "tournament_unlock_check", 0x800DC794u, "iii", 'v', 32, pp_thunk_tournament_unlock_check, 'g' };
