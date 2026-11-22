/*
 * _tr_tally — records one literal or match for the current block.
 *
 * Library: zlib _tr_tally (trees.c).
 *
 * Stores dist and lc in d_buf and l_buf and counts the symbol in the literal
 * or the length and distance trees. Returns 1 when the block should be
 * flushed: when the buffer is one short of full, or at level above 2 every
 * 4096 symbols if the estimated output would be under half the input and
 * matches are under half the symbols.
 *
 * ROM: 0x800AA028 (508 bytes)
 *
 * dc-keep: 80152260-80152567,8011E8FC-8011E96F   (the length / distance code tables and the distance extra bits: the variants keep them valid)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "deflate_native.h"
#include "native/nat.h"
#include "deflate_thunk.h"

s32 _tr_tally(internal_state *s, u32 dist, u32 lc);

/* _tr_tally @ 0x800AA028 */
s32 _tr_tally(internal_state *s, u32 dist, u32 lc)
{
    u16 *d_buf = (u16 *)s->d_buf;
    u8 *l_buf = (u8 *)s->l_buf;

    d_buf[s->last_lit] = (u16)dist;
    l_buf[s->last_lit++] = (u8)lc;
    if (dist == 0) {
        s->dyn_ltree[lc].freq++;
    } else {
        s->matches++;
        dist--;
        s->dyn_ltree[zlib_length_code[lc].code + LITERALS + 1].freq++;
        s->dyn_dtree[dist < 256 ? zlib_dist_code[dist].code : zlib_dist_code[256 + (dist >> 7)].code].freq++;
    }

    if (s->level > 2 && (s->last_lit & 4095) == 0) {
        u32 out_length = s->last_lit * 8;
        u32 in_length = (u32)((s32)s->strstart - s->block_start);
        s32 dcode;

        for (dcode = 0; dcode < D_CODES; dcode++)
            out_length += s->dyn_dtree[dcode].freq * (u32)(5 + arr_8011E8FC[dcode]);
        out_length >>= 3;
        if (s->matches < s->last_lit / 2 && out_length < in_length / 2)
            return 1;
    }
    return s->last_lit == s->lit_bufsize - 1;
}

PPRet pp_thunk__tr_tally(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    internal_state *s = (internal_state *)nat_obj_at(NAT_SID_internal_state, a[0].v.i);
    DflBind lb, db;

    dfl_bind(&lb, &s->l_buf, DFL_BUF_WINDOW);
    dfl_bind16(&db, &s->d_buf, 2 * DFL_BUF_WINDOW);
    r.i = (u32)_tr_tally(s, a[1].v.i, a[2].v.i);
    dfl_restore(&lb);
    dfl_restore(&db);
    dfl_flush(&lb);
    dfl_flush(&db);
    return r;
}
const PPPortInfo pp_info__tr_tally = { "_tr_tally", 0x800AA028u, "iii", 'i', 32, pp_thunk__tr_tally, 'g' };
