/*
 * flush_pending — zlib flush_pending: move pending output to the stream.
 *
 * Copies min(pending, avail_out) bytes from the deflate state's pending_out
 * to the stream's next_out, advancing next_out and pending_out and updating
 * total_out, avail_out and pending. When nothing is left pending,
 * pending_out is reset to the start of pending_buf.
 *
 * ROM: 0x800A80D0 (164 bytes)
 */
#include "pp_rt.h"

void pp_flush_pending(u32 strm);

void pp_flush_pending(u32 strm)
{
    {
        u32 len = (u32)pp_ld_s32(pp_ld_u32(strm + 24 /*z_stream_s.state*/) + 12 /*internal_state.pending*/);
        if (len > pp_ld_u32(strm + 16 /*z_stream_s.avail_out*/))
            len = pp_ld_u32(strm + 16 /*z_stream_s.avail_out*/);
        if (len == 0)
            return;
        pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(pp_ld_u32(strm + 12 /*z_stream_s.next_out*/)), pp_ai(pp_ld_u32(pp_ld_u32(strm + 24 /*z_stream_s.state*/) + 8 /*internal_state.pending_out*/)), pp_ai(len));
        pp_st_u32(strm + 12 /*z_stream_s.next_out*/, pp_ld_u32(strm + 12 /*z_stream_s.next_out*/) + len * 1u);
        ({ u32 _t2 = pp_ld_u32(strm + 24 /*z_stream_s.state*/) + 8 /*internal_state.pending_out*/; pp_st_u32(_t2, pp_ld_u32(_t2) + len * 1u); });
        pp_st_u32(strm + 20 /*z_stream_s.total_out*/, pp_ld_u32(strm + 20 /*z_stream_s.total_out*/) + len);
        pp_st_u32(strm + 16 /*z_stream_s.avail_out*/, pp_ld_u32(strm + 16 /*z_stream_s.avail_out*/) - len);
        ({ u32 _t5 = pp_ld_u32(strm + 24 /*z_stream_s.state*/) + 12 /*internal_state.pending*/; pp_st_s32(_t5, (s32)((u32)pp_ld_s32(_t5) - len)); });
        if (pp_ld_s32(pp_ld_u32(strm + 24 /*z_stream_s.state*/) + 12 /*internal_state.pending*/) == 0)
            {
                pp_st_u32(pp_ld_u32(strm + 24 /*z_stream_s.state*/) + 8 /*internal_state.pending_out*/, pp_ld_u32(pp_ld_u32(strm + 24 /*z_stream_s.state*/) + 4 /*internal_state.pending_buf*/));
            }
    }
}

PPRet pp_thunk_flush_pending(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_flush_pending(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_flush_pending = { "flush_pending", 0x800A80D0u, "i", 'v', 32, pp_thunk_flush_pending, 'g' };
