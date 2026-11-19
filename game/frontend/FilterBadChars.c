/*
 * FilterBadChars — checks an entered name against the list of disallowed words.
 *
 * Copies the 88-byte table of word pointers at 0x801149B4 to the stack and runs checkword on each entry until a null entry; returns the OR of the results
 * (nonzero when any word matched).
 *
 * Native: the table is bad_words (22 string pointers into the byte run bad_word_text, 0x80120678; the words are game data that the state
 * initialiser loads, not code), used in place: checkword does not write the words, so the original's copy of the table is not needed. The
 * list ends at the first entry that is null or points at an empty string; the original read past the 22 entries (its stack) when the
 * table had no such entry, the native loop stops at 22. The name is a `u8 *` (checkword overwrites the letters it matches); the thunk gives
 * it a window of the bytes at its address.
 *
 * ROM: 0x800F084C (200 bytes)
 *
 * dc-direct: 0x800F0674=frontend/checkword.c
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_buf.h"
#include "native/nat_idx.h"
#include "rom_calls.h"
#undef FilterBadChars    /* rom_calls.h: the registry call of this function */
#undef checkword         /* the converted function, called directly */

s32 pp_checkword(const u8 *op, u8 *wp);
u8 pp_FilterBadChars(u8 *name);

#define BAD_WORDS 22

/* FilterBadChars @ 0x800F084C */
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

PPRet pp_thunk_FilterBadChars(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    NatWin w;
    u8 *name = nat_win_open(&w, a[0].v.i, NAT_WIN);
    u32 sp_addr;

    nat_win_map(&w);
    r.i = pp_FilterBadChars(name);
    sp_addr = nat_map_n64(unk_80156948);        /* checkword leaves the match start as an address */
    nat_win_unmap(&w);
    nat_win_close(&w);
    unk_80156948 = (u8 *)nat_map_host(sp_addr);
    return r;
}
const PPPortInfo pp_info_FilterBadChars = { "FilterBadChars", 0x800F084Cu, "i", 'i', 8, pp_thunk_FilterBadChars, 'g' };
