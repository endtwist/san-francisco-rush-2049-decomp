/*
 * FilterBadChars — checks an entered name against the list of disallowed words.
 *
 * Runs checkword over each word of the table bad_words until an empty entry and returns the OR of the results (nonzero when any word matched). checkword overwrites the
 * letters it matches, so the name is a writable `u8 *`.
 *
 * Native: bad_words holds 22 string pointers into the byte run bad_word_text (game data that the state initialiser loads, not code); the words are used in place because
 * checkword does not write them. The list ends at the first entry that is null or points at an empty string; the original read past the 22 entries when the table had no
 * such entry, the native loop stops at 22.
 *
 * ROM: 0x800F084C (200 bytes)
 *
 * dc-direct: 0x800F0674=frontend/checkword.c
 */
#include "native/types.h"
#include "native/nat_idx.h"

s32 pp_checkword(const u8 *op, u8 *wp);

#define BAD_WORDS 22

u8 pp_FilterBadChars(u8 *name)
{
    u8 r = 0;
    s32 i;

    for (i = 0; i < BAD_WORDS; i++) {
        const u8 *word = bad_words.word[nat_idx(i, BAD_WORDS)];

        if (word == NULL || *word == 0)
            break;
        r = (u8)(r | (u8)pp_checkword(word, name));
    }
    return r;
}
