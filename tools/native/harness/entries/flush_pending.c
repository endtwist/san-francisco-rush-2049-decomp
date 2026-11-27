/*
 * flush_pending -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The argument is the z_stream in deflate_mem's frame: a host record made from the frame words for the call and written back after it, its state the
 * record its state word names, whose strm is the host record for the call (dc_zstream.h).
 */
#include "dc_zstream.h"

void flush_pending(z_stream_s *strm);

static PPRet dc_thunk_flush_pending(const PPArg *a)
{
    PPRet r;
    z_stream_s *strm;

    memset(&r, 0, sizeof r);
    dc_begin();
    strm = dc_zstream_in(a[0].v.i, NULL);
    if (strm != NULL && strm->state != NULL && strm->state != NAT_PTR_NONE) {
        void *keep = strm->state->strm;

        strm->state->strm = strm;
        flush_pending(strm);
        strm->state->strm = keep;
    } else {
        flush_pending(strm);
    }
    dc_zstream_out();
    dc_end();
    return r;
}
const PPPortInfo dc_info_flush_pending = { "flush_pending", 0x800A80D0u, "i", 'v', 32, dc_thunk_flush_pending, 'g' };
