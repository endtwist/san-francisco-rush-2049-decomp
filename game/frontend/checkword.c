/*
 * checkword — tests whether a word occurs in a string, ignoring spaces between its letters.
 *
 * op is the word, wp the string being checked. It finds the first character of the word in the string, then matches the rest of the word against
 * what follows, skipping spaces in the word, and treating repeated letters as one. Saves the word pointer in 0x80156940 and the match start in 0x80156948.
 * Returns nonzero on a match.
 *
 * ROM: 0x800F0674 (472 bytes)
 * Native: the word and the string are `u8 *` into windows of the bytes at their N64 addresses (native/nat_buf.h; the thunk maps them, so the match start the function leaves in
 * unk_80156948 exits as the address it has in the string); the three static locals are the members unk_80156940 (the word's address), unk_80156948 (the match start, a pointer
 * into the string) and unk_80156950 (the skip counter). The recursion passes the word it was called with instead of reading its address back.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_buf.h"

s32 pp_checkword(const u8 *op, u8 *wp);

/* NOTE: static local checkword.cnt at 0x80156950 (data/linkaddrs.txt, verified in retail code): unk_80156950 */
/* NOTE: static local checkword.sp at 0x80156948 (data/linkaddrs.txt, verified in retail code): unk_80156948 */
/* NOTE: static local checkword.op1 at 0x80156940 (data/linkaddrs.txt, verified in retail code): unk_80156940 */

s32 pp_checkword(const u8 *op, u8 *wp)
{
    const u8 *op0 = op;

    unk_80156940 = nat_map_n64(op);
    while (1) {
        if (!*wp)
            return 0;
        if (*wp == *op)
            break;
        wp++;
    }
    unk_80156948 = wp;
    while (*wp == *op)
        wp++;
    while (*op && op[0] == op[1])
        op++;
    while (1) {
        while (*++op == 32)
            ;
        if (!*op)
            break;
        for (unk_80156950 = 0; 1; wp++, unk_80156950--) {
            while (!((*wp >= 65 && *wp <= 90) || (*wp >= 48 && *wp <= 57)))
                wp++;
            if (*wp == *op)
                break;
            if (!*wp || !unk_80156950)
                return pp_checkword(op0, unk_80156948 + 1);
        }
        do {
            wp++;
        } while (*wp == *op && op[0] != op[1]);
    }
    while (unk_80156948 < wp)
        *unk_80156948++ = 33;
    pp_checkword(op0, wp);
    return 1;
}

PPRet pp_thunk_checkword(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    NatWin2 x;
    u8 *o, *w;
    u32 sp_addr;

    nat_win2_open(&x, a[0].v.i, NAT_WIN, a[1].v.i, NAT_WIN, &o, &w);
    nat_win_map(&x.w[0]);
    if (!x.shared) {
        nat_win_map(&x.w[1]);
    }
    r.i = (u32)pp_checkword(o, w);
    sp_addr = nat_map_n64(unk_80156948);        /* the match start leaves the call as an address */
    if (!x.shared) {
        nat_win_unmap(&x.w[1]);
    }
    nat_win_unmap(&x.w[0]);
    nat_win2_close(&x);
    unk_80156948 = (u8 *)nat_map_host(sp_addr);
    return r;
}
const PPPortInfo pp_info_checkword = { "checkword", 0x800F0674u, "ii", 'i', 32, pp_thunk_checkword, 'g' };
