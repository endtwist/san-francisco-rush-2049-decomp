/*
 * fill_window — zlib fill_window: refill the deflate window from the input.
 *
 * Tops up the sliding window of the deflate state `s` from the stream's
 * next_in until at least MIN_LOOKAHEAD (262) bytes are ahead of strstart or
 * the input runs out. When strstart has moved past w_size + MAX_DIST the
 * upper half of the window is copied down by w_size and every hash head and
 * prev entry, match_start, strstart and block_start are rebased (entries
 * that would go negative become 0). After each read the rolling hash ins_h
 * is re-primed from the first two bytes once lookahead reaches 3.
 * The static helper read_buf copies up to `size` bytes from the stream and
 * advances next_in, avail_in and total_in; it has no ROM address of its own.
 *
 * ROM: 0x800AA454 (692 bytes)
 *
 * dc-inline: 0x80007C68   (memcpy: the window slide and read_buf copy directly)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "deflate_native.h"
#include "deflate_thunk.h"

void fill_window(internal_state *s);

static s32 read_buf(z_stream_s *strm, u8 *buf, u32 size)
{
    u32 len = strm->avail_in;

    if (len > size)
        len = size;
    if (len == 0)
        return 0;
    strm->avail_in -= len;
    memcpy(buf, strm->next_in, len);
    strm->next_in = (u8 *)strm->next_in + len;
    strm->total_in += len;
    return (s32)len;
}

/* fill_window @ 0x800AA454 */
void fill_window(internal_state *s)
{
    z_stream_s *strm = (z_stream_s *)s->strm;
    u8 *window = (u8 *)s->window;
    u32 n;
    u32 m;
    u16 *p;
    u32 more;
    u32 wsize = s->w_size;

    do {
        more = s->window_size - s->lookahead - s->strstart;
        if (more == 0 && s->strstart == 0 && s->lookahead == 0) {
            more = wsize;
        } else if (more == (u32)-1) {
            more--;
        } else if (s->strstart >= wsize + (s->w_size - MIN_LOOKAHEAD)) {
            memcpy(window, window + wsize, wsize);
            s->match_start -= wsize;
            s->strstart -= wsize;
            s->block_start -= (s32)wsize;
            n = s->hash_size;
            p = (u16 *)s->head + n;
            do {
                m = *--p;
                *p = (u16)(m >= wsize ? m - wsize : (u32)0);
            } while (--n);
            n = wsize;
            p = (u16 *)s->prev + n;
            do {
                m = *--p;
                *p = (u16)(m >= wsize ? m - wsize : (u32)0);
            } while (--n);
            more += wsize;
        }
        if (strm->avail_in == 0)
            return;
        n = (u32)read_buf(strm, window + s->strstart + s->lookahead, more);
        s->lookahead += n;
        if (s->lookahead >= MIN_MATCH) {
            s->ins_h = window[s->strstart];
            s->ins_h = ((s->ins_h << (s->hash_shift & 31)) ^ window[s->strstart + 1]) & s->hash_mask;
        }
    } while (s->lookahead < MIN_LOOKAHEAD && strm->avail_in != 0);
}

PPRet pp_thunk_fill_window(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    internal_state *s = (internal_state *)nat_obj_at(NAT_SID_internal_state, a[0].v.i);
    void *strm_word = s->strm;
    z_stream_s *strm = (z_stream_s *)nat_obj_at(NAT_SID_z_stream_s, nat_map_n64(strm_word));
    DflBind win, head, prv, in;

    s->strm = strm;
    dfl_bind(&win, &s->window, s->window_size);
    dfl_bind16(&head, &s->head, 2 * s->hash_size);
    dfl_bind16(&prv, &s->prev, 2 * s->w_size);
    dfl_bind(&in, &strm->next_in, strm->avail_in);
    fill_window(s);
    dfl_restore(&win);
    dfl_restore(&head);
    dfl_restore(&prv);
    dfl_restore(&in);
    s->strm = strm_word;
    dfl_flush(&win);
    dfl_flush(&head);
    dfl_flush(&prv);
    dfl_flush(&in);
    return r;
}
const PPPortInfo pp_info_fill_window = { "fill_window", 0x800AA454u, "i", 'v', 32, pp_thunk_fill_window, 'g' };
