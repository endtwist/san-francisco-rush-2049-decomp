/*
 * flush_pending — zlib flush_pending: move pending output to the stream.
 *
 * Copies min(pending, avail_out) bytes from the deflate state's pending_out
 * to the stream's next_out, advancing next_out and pending_out and updating
 * total_out, avail_out and pending. When nothing is left pending,
 * pending_out is reset to the start of pending_buf.
 *
 * ROM: 0x800A80D0 (164 bytes)
 *
 * dc-inline: 0x80007C68   (memcpy: the native code copies directly)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "deflate_native.h"
#include "deflate_thunk.h"

void flush_pending(z_stream_s *strm);

/* flush_pending @ 0x800A80D0 */
void flush_pending(z_stream_s *strm)
{
    internal_state *s = strm->state;
    u32 len = (u32)s->pending;

    if (len > strm->avail_out)
        len = strm->avail_out;
    if (len == 0)
        return;
    memcpy(strm->next_out, s->pending_out, len);
    strm->next_out = (u8 *)strm->next_out + len;
    s->pending_out = (u8 *)s->pending_out + len;
    strm->total_out += len;
    strm->avail_out -= len;
    s->pending -= len;
    if (s->pending == 0)
        s->pending_out = s->pending_buf;
}
