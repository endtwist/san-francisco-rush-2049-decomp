/*
 * checkword — tests whether a word occurs in a string, ignoring spaces between its letters.
 *
 * op is the word, wp the string being checked. It finds the first character of the word in the string, then matches the rest of the word against what follows,
 * skipping spaces in the word and treating repeated letters as one. Matched letters are overwritten. Remembers the word and the match start in checkword_word and
 * checkword_match. Returns nonzero on a match.
 *
 * ROM: 0x800F0674 (472 bytes)
 * Native: the word and the string are `u8 *`; the three static locals of the original are the roots checkword_word (the word the call was given), checkword_match (the
 * match start, a pointer into the string) and checkword_skip (the skip counter). The recursion passes the word it was called with.
 */
#include "native/types.h"

s32 pp_checkword(const u8 *op, u8 *wp)
{
    const u8 *op0 = op;

    checkword_word = (u8 *)op;
    while (*wp && *wp != *op)
        wp++;
    if (!*wp)
        return 0;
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
