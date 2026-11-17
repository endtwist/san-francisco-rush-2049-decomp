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
 */
#include "pp_rt.h"

static s32 pp_read_buf(u32 strm, u32 buf, u32 size);
void pp_fill_window(u32 s);

static
s32 pp_read_buf(u32 strm, u32 buf, u32 size)
{
    {
        u32 len = pp_ld_u32(strm + 4 /*z_stream_s.avail_in*/);
        if (len > size)
            len = size;
        if (len == 0)
            return 0;
        pp_st_u32(strm + 4 /*z_stream_s.avail_in*/, pp_ld_u32(strm + 4 /*z_stream_s.avail_in*/) - len);
        pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(buf), pp_ai(pp_ld_u32(strm + 0 /*z_stream_s.next_in*/)), pp_ai(len));
        pp_st_u32(strm + 0 /*z_stream_s.next_in*/, pp_ld_u32(strm + 0 /*z_stream_s.next_in*/) + len * 1u);
        pp_st_u32(strm + 8 /*z_stream_s.total_in*/, pp_ld_u32(strm + 8 /*z_stream_s.total_in*/) + len);
        return (s32)len;
    }
}

void pp_fill_window(u32 s)
{
    {
        u32 n;
        u32 m;
        u32 p;
        u32 more;
        u32 wsize = pp_ld_u32(s + 20 /*internal_state.w_size*/);
        do
            {
                more = pp_ld_u32(s + 36 /*internal_state.window_size*/) - pp_ld_u32(s + 92 /*internal_state.lookahead*/) - pp_ld_u32(s + 84 /*internal_state.strstart*/);
                if (more == 0 && pp_ld_u32(s + 84 /*internal_state.strstart*/) == 0 && pp_ld_u32(s + 92 /*internal_state.lookahead*/) == 0)
                    {
                        more = wsize;
                    }
                else
                    if (more == (u32)-1)
                        {
                            more--;
                        }
                    else
                        if (pp_ld_u32(s + 84 /*internal_state.strstart*/) >= wsize + (pp_ld_u32(s + 20 /*internal_state.w_size*/) - (258 + 3 + 1)))
                            {
                                pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(pp_ld_u32(s + 32 /*internal_state.window*/)), pp_ai(pp_ld_u32(s + 32 /*internal_state.window*/) + wsize * 1u), pp_ai(wsize));
                                pp_st_u32(s + 88 /*internal_state.match_start*/, pp_ld_u32(s + 88 /*internal_state.match_start*/) - wsize);
                                pp_st_u32(s + 84 /*internal_state.strstart*/, pp_ld_u32(s + 84 /*internal_state.strstart*/) - wsize);
                                pp_st_s32(s + 68 /*internal_state.block_start*/, pp_ld_s32(s + 68 /*internal_state.block_start*/) - (s32)wsize);
                                n = pp_ld_u32(s + 52 /*internal_state.hash_size*/);
                                p = pp_ld_u32(s + 44 /*internal_state.head*/) + n * 2u;
                                do
                                    {
                                        m = pp_ld_u16(({ u32 _o = p; p -= 2u; p; }));
                                        pp_st_u16(p, (u16)(m >= wsize ? m - wsize : (u32)0));
                                    }
                                while (--n);
                                n = wsize;
                                p = pp_ld_u32(s + 40 /*internal_state.prev*/) + n * 2u;
                                do
                                    {
                                        m = pp_ld_u16(({ u32 _o = p; p -= 2u; p; }));
                                        pp_st_u16(p, (u16)(m >= wsize ? m - wsize : (u32)0));
                                    }
                                while (--n);
                                more = more + wsize;
                            }
                if (pp_ld_u32(pp_ld_u32(s + 0 /*internal_state.strm*/) + 4 /*z_stream_s.avail_in*/) == 0)
                    return;
                ;
                n = (u32)pp_read_buf(pp_ld_u32(s + 0 /*internal_state.strm*/), pp_ld_u32(s + 32 /*internal_state.window*/) + pp_ld_u32(s + 84 /*internal_state.strstart*/) * 1u + pp_ld_u32(s + 92 /*internal_state.lookahead*/) * 1u, more);
                pp_st_u32(s + 92 /*internal_state.lookahead*/, pp_ld_u32(s + 92 /*internal_state.lookahead*/) + n);
                if (pp_ld_u32(s + 92 /*internal_state.lookahead*/) >= 3)
                    {
                        pp_st_u32(s + 48 /*internal_state.ins_h*/, pp_ld_u8(pp_ld_u32(s + 32 /*internal_state.window*/) + pp_ld_u32(s + 84 /*internal_state.strstart*/) * 1u));
                        pp_st_u32(s + 48 /*internal_state.ins_h*/, ((pp_ld_u32(s + 48 /*internal_state.ins_h*/) << (pp_ld_u32(s + 64 /*internal_state.hash_shift*/) & 31)) ^ pp_ld_u8(pp_ld_u32(s + 32 /*internal_state.window*/) + (pp_ld_u32(s + 84 /*internal_state.strstart*/) + 1) * 1u)) & pp_ld_u32(s + 60 /*internal_state.hash_mask*/));
                    }
            }
        while (pp_ld_u32(s + 92 /*internal_state.lookahead*/) < 258 + 3 + 1 && pp_ld_u32(pp_ld_u32(s + 0 /*internal_state.strm*/) + 4 /*z_stream_s.avail_in*/) != 0);
    }
}

PPRet pp_thunk_fill_window(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_fill_window(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_fill_window = { "fill_window", 0x800AA454u, "i", 'v', 32, pp_thunk_fill_window, 'g' };
