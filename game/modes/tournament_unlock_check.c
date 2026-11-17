/*
 * tournament_unlock_check — sets the text of five blit rows from two 4-byte strings.
 *
 * Copies the 4 bytes at arg1 to arg0+2..5 and the 4 bytes at arg2 to arg0+6..9, then for
 * each of the five blit objects held at arg0+12, +16, ... points its text at the first
 * copy for the object at index 8 (the third) and at the second copy for the others, sets
 * its byte +24 from the fourth byte of the matching source, and calls UpdateBlit.
 * Despite its name it checks no unlock.
 *
 * ROM: 0x800DC794 (248 bytes)
 */
#include "pp_rt.h"

void pp_tournament_unlock_check(u32 arg0, u32 arg1, u32 arg2);

/* tournament_unlock_check @ 0x800DC794 */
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
                pp_call_v(0x80094EC8u, "i", "UpdateBlit", 1, pp_ai(pp_ld_u32(var_s0 + 12 * 1u)));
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
