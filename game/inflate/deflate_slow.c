/*
 * deflate_slow — zlib deflate_slow: lazy-matching compressor.
 *
 * Compresses the input of the deflate state `s` (the internal_state of a
 * zlib 1.0.x stream) with lazy match evaluation: each position's longest
 * match is held back one byte and only emitted if the next position does
 * not find a longer one. A length-3 match more than 4096 bytes back is
 * dropped. Matches and literals are tallied into blocks and written out
 * through _tr_flush_block; flush_pending moves the output to the stream.
 * The ROM routine takes no flush argument and always behaves as Z_FINISH:
 * the last block carries the eof flag. Returns 0 when the output buffer
 * fills before the input is consumed, 2 when it fills during the final
 * flush, and 1 when everything has been written.
 *
 * The zlib helpers it calls (fill_window, longest_match, _tr_tally,
 * _tr_flush_block, flush_pending) are the converted functions, called directly.
 *
 * ROM: 0x800AA708 (1068 bytes)  deflate_slow
 *
 * dc-inline: 0x80007C68   (memcpy: fill_window and flush_pending copy directly)
 * dc-direct: 0x800AA454=inflate/fill_window.c, 0x800AA224=inflate/longest_match.c, 0x800AA028=inflate/_tr_tally.c, 0x800A99C8=inflate/_tr_flush_block.c, 0x800A80D0=inflate/flush_pending.c, 0x800A81FC=inflate/init_block.c, 0x800A9390=inflate/build_tree.c, 0x800A9710=inflate/scan_tree.c, 0x800A8778=inflate/send_tree.c, 0x800A8D9C=inflate/_tr_stored_block.c, 0x800A8284=inflate/compress_block.c, 0x800A8174=inflate/bi_windup.c, 0x800A928C=inflate/pqdownheap.c, 0x800A9054=inflate/gen_bitlen.c, 0x800A8F64=inflate/gen_codes.c
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "deflate_native.h"
#include "deflate_thunk.h"

#define TOO_FAR 4096

s32 deflate_slow(internal_state *s);
void fill_window(internal_state *s);
u32 longest_match(internal_state *s, u16 cur_match);
s32 _tr_tally(internal_state *s, u32 dist, u32 lc);
u32 _tr_flush_block(internal_state *s, const u8 *buf, u32 stored_len, s32 eof);
void flush_pending(z_stream_s *strm);

/* zlib INSERT_STRING: hash the three bytes at `str`, chain the previous head and make `str` the new head */
#define INSERT_STRING(s, str, match_head)                                                                                   \
    ((s)->ins_h = (((s)->ins_h << ((s)->hash_shift & 31)) ^ ((const u8 *)(s)->window)[(str) + (MIN_MATCH - 1)]) & (s)->hash_mask, \
     ((u16 *)(s)->prev)[(str) & (s)->w_mask] = (match_head) = ((u16 *)(s)->head)[(s)->ins_h],                              \
     ((u16 *)(s)->head)[(s)->ins_h] = (u16)(str))

/* zlib FLUSH_BLOCK_ONLY: the block from block_start to strstart goes through _tr_flush_block, the output to the stream */
static void flush_block_only(internal_state *s, s32 eof)
{
    const u8 *window = (const u8 *)s->window;

    _tr_flush_block(s, s->block_start >= 0 ? window + s->block_start : NULL, (u32)((s32)s->strstart - s->block_start), eof);
    s->block_start = (s32)s->strstart;
    flush_pending((z_stream_s *)s->strm);
}

/* deflate_slow @ 0x800AA708 */
s32 deflate_slow(internal_state *s)
{
    u16 hash_head = 0;
    s32 bflush;
    const u8 *window = (const u8 *)s->window;
    z_stream_s *strm = (z_stream_s *)s->strm;

    for (;;) {
        if (s->lookahead < MIN_LOOKAHEAD) {
            fill_window(s);
            if (s->lookahead == 0)
                break;
        }
        if (s->lookahead >= MIN_MATCH)
            INSERT_STRING(s, s->strstart, hash_head);

        s->prev_length = s->match_length, s->prev_match = (u16)s->match_start;
        s->match_length = MIN_MATCH - 1;

        if (hash_head != 0 && s->prev_length < s->max_lazy_match && s->strstart - hash_head <= s->w_size - MIN_LOOKAHEAD) {
            s->match_length = longest_match(s, hash_head);
            if (s->match_length <= 5 && (s->match_length == MIN_MATCH && s->strstart - s->match_start > TOO_FAR))
                s->match_length = MIN_MATCH - 1;
        }
        if (s->prev_length >= MIN_MATCH && s->match_length <= s->prev_length) {
            u32 max_insert = s->strstart + s->lookahead - MIN_MATCH;

            bflush = _tr_tally(s, s->strstart - 1 - s->prev_match, s->prev_length - MIN_MATCH);
            s->lookahead -= s->prev_length - 1;
            s->prev_length -= 2;
            do {
                if (++s->strstart <= max_insert)
                    INSERT_STRING(s, s->strstart, hash_head);
            } while (--s->prev_length != 0);
            s->match_available = 0;
            s->match_length = MIN_MATCH - 1;
            s->strstart++;

            if (bflush) {
                flush_block_only(s, 0);
                if (strm->avail_out == 0)
                    return 0;
            }
        } else if (s->match_available) {
            if (_tr_tally(s, 0, window[s->strstart - 1]))
                flush_block_only(s, 0);
            s->strstart++;
            s->lookahead--;
            if (strm->avail_out == 0)
                return 0;
        } else {
            s->match_available = 1;
            s->strstart++;
            s->lookahead--;
        }
    }
    if (s->match_available) {
        _tr_tally(s, 0, window[s->strstart - 1]);
        s->match_available = 0;
    }
    flush_block_only(s, 1);
    if (strm->avail_out == 0)
        return 2;
    return 1;
}

PPRet pp_thunk_deflate_slow(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    internal_state *s = (internal_state *)nat_obj_at(NAT_SID_internal_state, a[0].v.i);
    void *strm_word = s->strm;
    z_stream_s *strm = (z_stream_s *)nat_obj_at(NAT_SID_z_stream_s, nat_map_n64(strm_word));
    DflBind pend, pout, win, head, prv, lb, db, in, out;

    s->strm = strm;
    dfl_bind(&pend, &s->pending_buf, DFL_BUF_WINDOW);
    dfl_bind_inner(&pout, &s->pending_out, &pend);
    dfl_bind(&win, &s->window, 2 * DFL_BUF_WINDOW);   /* fixed sizes: the state's window_size / hash_size are words the call may not read, and a replay holds the others as 0 */
    dfl_bind16(&head, &s->head, 2 * DFL_BUF_WINDOW);
    dfl_bind16(&prv, &s->prev, 2 * DFL_BUF_WINDOW);
    dfl_bind(&lb, &s->l_buf, DFL_BUF_WINDOW);
    dfl_bind16(&db, &s->d_buf, 2 * DFL_BUF_WINDOW);
    dfl_bind(&in, &strm->next_in, strm->avail_in);
    dfl_bind(&out, &strm->next_out, strm->avail_out);
    r.i = (u32)deflate_slow(s);
    dfl_restore(&out);
    dfl_restore(&in);
    dfl_restore(&pout);
    dfl_restore(&pend);
    dfl_restore(&win);
    dfl_restore(&head);
    dfl_restore(&prv);
    dfl_restore(&lb);
    dfl_restore(&db);
    s->strm = strm_word;
    dfl_flush(&out);
    dfl_flush(&in);
    dfl_flush(&pend);
    dfl_flush(&win);
    dfl_flush(&head);
    dfl_flush(&prv);
    dfl_flush(&lb);
    dfl_flush(&db);
    return r;
}
const PPPortInfo pp_info_deflate_slow = { "deflate_slow", 0x800AA708u, "i", 'i', 32, pp_thunk_deflate_slow, 'g' };
