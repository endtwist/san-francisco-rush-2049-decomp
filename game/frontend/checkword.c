/*
 * checkword — tests whether a word occurs in a string, ignoring spaces between its letters.
 *
 * op is the word, wp the string being checked. It finds the first character of the word in the string, then matches the rest of the word against
 * what follows, skipping spaces in the word, and treating repeated letters as one. Saves the word pointer in 0x80156940 and the match start in 0x80156948.
 * Returns nonzero on a match.
 *
 * ROM: 0x800F0674 (472 bytes)
 */
#include "pp_rt.h"

s32 pp_checkword(u32 op, u32 wp);

/* NOTE: static local checkword.cnt at 0x80156950 (data/linkaddrs.txt, verified in retail code) */

/* NOTE: static local checkword.sp at 0x80156948 (data/linkaddrs.txt, verified in retail code) */

/* NOTE: static local checkword.op1 at 0x80156940 (data/linkaddrs.txt, verified in retail code) */

s32 pp_checkword(u32 op, u32 wp)
{
    {
        pp_st_u32(0x80156940u, op);
        while (1)
            {
                if (!pp_ld_u8(wp))
                    return 0;
                if (pp_ld_u8(wp) == pp_ld_u8(op))
                    break;
                wp++;
            }
        pp_st_u32(0x80156948u, wp);
        while (pp_ld_u8(wp) == pp_ld_u8(op))
            wp++;
        while (pp_ld_u8(op) && pp_ld_u8(op + 0 * 1u) == pp_ld_u8(op + 1 * 1u))
            op++;
        while (1)
            {
                while (pp_ld_u8(++op) == 32)
                    ;
                if (!pp_ld_u8(op))
                    break;
                for (pp_st_s16(0x80156950u, 0); 1; wp++, ({ u32 _t1 = 0x80156950u; s16 _o = pp_ld_s16(_t1); s16 _n = (s16)(_o - 1); pp_st_s16(_t1, _n); _o; }))
                    {
                        while (!((pp_ld_u8(wp) >= 65 && pp_ld_u8(wp) <= 90) || (pp_ld_u8(wp) >= 48 && pp_ld_u8(wp) <= 57)))
                            wp++;
                        if (pp_ld_u8(wp) == pp_ld_u8(op))
                            break;
                        if (!pp_ld_u8(wp) || !pp_ld_s16(0x80156950u))
                            return pp_checkword(pp_ld_u32(0x80156940u), pp_ld_u32(0x80156948u) + 1 * 1u);
                    }
                do
                    {
                        wp++;
                    }
                while (pp_ld_u8(wp) == pp_ld_u8(op) && pp_ld_u8(op + 0 * 1u) != pp_ld_u8(op + 1 * 1u));
            }
        while (pp_ld_u32(0x80156948u) < wp)
            pp_st_u8(({ u32 _t2 = 0x80156948u; u32 _o = pp_ld_u32(_t2); u32 _n = _o + 1; pp_st_u32(_t2, _n); _o; }), 33);
        pp_checkword(pp_ld_u32(0x80156940u), wp);
        return 1;
    }
}

PPRet pp_thunk_checkword(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_checkword(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_checkword = { "checkword", 0x800F0674u, "ii", 'i', 32, pp_thunk_checkword, 'g' };
