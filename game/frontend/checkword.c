/*
 * checkword — tests whether a word occurs in a string, ignoring spaces between its letters.
 *
 * op is the word, wp the string being checked. It finds the first character of the word in the string, then matches the rest of the word against
 * what follows, skipping spaces in the word, and treating repeated letters as one. Saves the word pointer and the match start in static words.
 * Returns nonzero on a match.
 *
 * ROM: 0x800F0674 (472 bytes)
 * Native: the word and the string are `u8 *`; the three static locals of the original are the roots checkword_word (the word the call was given), checkword_match (the match start, a
 * pointer into the string) and checkword_skip (the skip counter). The recursion passes the word it was called with instead of reading its address back. The thunk (registry edge)
 * maps the two byte strings to windows and hands the pointers the roots keep back as the words they were given.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_buf.h"

s32 pp_checkword(const u8 *op, u8 *wp);

s32 pp_checkword(const u8 *op, u8 *wp)
{
    const u8 *op0 = op;

    checkword_word = (u8 *)op;
    while (1) {
        if (!*wp)
            return 0;
        if (*wp == *op)
            break;
        wp++;
    }
    checkword_match = wp;
    while (*wp == *op)
        wp++;
    while (*op && op[0] == op[1])
        op++;
    while (1) {
        while (*++op == 32)
            ;
        if (!*op)
            break;
        for (checkword_skip = 0; 1; wp++, checkword_skip--) {
            while (!((*wp >= 65 && *wp <= 90) || (*wp >= 48 && *wp <= 57)))
                wp++;
            if (*wp == *op)
                break;
            if (!*wp || !checkword_skip)
                return pp_checkword(op0, checkword_match + 1);
        }
        do {
            wp++;
        } while (*wp == *op && op[0] != op[1]);
    }
    while (checkword_match < wp)
        *checkword_match++ = 33;
    pp_checkword(op0, wp);
    return 1;
}

PPRet pp_thunk_checkword(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    NatWin2 x;
    u8 *o, *w;
    u32 sp_addr;
    u32 word_addr = a[0].v.i;

    nat_win2_open(&x, a[0].v.i, NAT_WIN, a[1].v.i, NAT_WIN, &o, &w);
    nat_win_map(&x.w[0]);
    if (!x.shared) {
        nat_win_map(&x.w[1]);
    }
    r.i = (u32)pp_checkword(o, w);
    sp_addr = nat_map_n64(checkword_match);        /* the match start leaves the call as an address */
    if (!x.shared) {
        nat_win_unmap(&x.w[1]);
    }
    nat_win_unmap(&x.w[0]);
    nat_win2_close(&x);
    checkword_match = (u8 *)nat_map_host(sp_addr);
    checkword_word = (u8 *)nat_map_host(word_addr);
    return r;
}
const PPPortInfo pp_info_checkword = { "checkword", 0x800F0674u, "ii", 'i', 32, pp_thunk_checkword, 'g' };
