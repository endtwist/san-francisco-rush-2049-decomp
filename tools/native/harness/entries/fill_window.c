/*
 * fill_window -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The deflate state's strm names the z_stream in deflate_mem's frame: the stream is a host record made from the frame words for the call and written
 * back after it (dc_zstream.h).
 */
#include "dc_zstream.h"

void fill_window(internal_state *s);

static PPRet dc_thunk_fill_window(const PPArg *a)
{
    PPRet r;
    internal_state *s;

    memset(&r, 0, sizeof r);
    dc_begin();
    s = (internal_state *)dc_arg_struct(NAT_SID_internal_state, a[0].v.i);
    DC_ZSTATE_CALL(s, a[0].v.i, fill_window(s));
    dc_end();
    return r;
}
const PPPortInfo dc_info_fill_window = { "fill_window", 0x800AA454u, "i", 'v', 32, dc_thunk_fill_window, 'g' };
