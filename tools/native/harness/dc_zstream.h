/*
 * dc_zstream.h -- the z_stream of a deflate call, for the hand entries of the deflate helpers (tools/native/harness/entries: deflate_slow, fill_window,
 * flush_pending).
 *
 * The original's z_stream is a local of deflate_mem: the deflate state's `strm` word names a record in deflate_mem's frame (the shadow stack of the
 * case), which the state import has no record for (the import makes records of the image, not of a frame). A helper called with the state, or with
 * the stream itself, reads and writes the stream's counters and buffer pointers. The entry makes the stream a host record from the frame words
 * (next_in / next_out as the places of the image the words name, the counters as they are, state = the state record), points the state's strm at it
 * for the call, and writes the members back to the frame words afterwards (dc_end order: before the state export), as the original's stores into its
 * caller's frame. N64 layout (zlib's z_stream_s): next_in +0, avail_in +4, total_in +8, next_out +12, avail_out +16, total_out +20, state +24 (the layout table: the ROM build has no msg word).
 */
#ifndef DC_ZSTREAM_H
#define DC_ZSTREAM_H
#include "native/types.h"

static z_stream_s dc_zs;      /* the host record of the frame's stream */
static u32 dc_zs_at;          /* its N64 address (0: none made) */

/* the stream at the N64 address `at` (a frame word of the case) as the host record, its state the record `s` (NULL: the frame's state word) */
static z_stream_s *dc_zstream_in(u32 at, internal_state *s)
{
    dc_zs_at = 0;
    if (at == 0 || (at & 3u)) return NULL;
    dc_zs.next_in = dc_arg_struct(-1, nt_rd32(at + 0));
    dc_zs.avail_in = nt_rd32(at + 4);
    dc_zs.total_in = nt_rd32(at + 8);
    dc_zs.next_out = dc_arg_struct(-1, nt_rd32(at + 12));
    dc_zs.avail_out = nt_rd32(at + 16);
    dc_zs.total_out = nt_rd32(at + 20);
    dc_zs.state = s != NULL ? s : (internal_state *)dc_arg_struct(NAT_SID_internal_state, nt_rd32(at + 24));
    dc_zs_at = at;
    return &dc_zs;
}

/* the members back to the frame words, as the original's stores left them */
static void dc_zstream_out(void)
{
    u32 at = dc_zs_at;

    if (at == 0) return;
    nt_wr32(at + 0, dc_ret_ptr(dc_zs.next_in));
    nt_wr32(at + 4, dc_zs.avail_in);
    nt_wr32(at + 8, dc_zs.total_in);
    nt_wr32(at + 12, dc_ret_ptr(dc_zs.next_out));
    nt_wr32(at + 16, dc_zs.avail_out);
    nt_wr32(at + 20, dc_zs.total_out);
    dc_zs_at = 0;
}

/* a call with the deflate state: its strm is the frame's stream for the call; the member keeps the word it had (the import's) afterwards */
#define DC_ZSTATE_CALL(s_, n64_, call_)                                                     \
    do {                                                                                    \
        internal_state *zs_s = (s_);                                                       \
        z_stream_s *zs_keep = zs_s != NULL && zs_s != NAT_PTR_NONE ? zs_s->strm : NULL;     \
        if (zs_s != NULL && zs_s != NAT_PTR_NONE) {                                         \
            z_stream_s *zs_m = dc_zstream_in(nt_rd32((n64_) + 0), zs_s);                    \
            if (zs_m != NULL) zs_s->strm = zs_m;                                            \
        }                                                                                   \
        call_;                                                                              \
        dc_zstream_out();                                                                   \
        if (zs_s != NULL && zs_s != NAT_PTR_NONE) zs_s->strm = zs_keep;                     \
    } while (0)
#endif
