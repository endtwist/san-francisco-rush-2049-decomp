/*
 * text_draw_fitted — draws a text string shortened to a maximum pixel width.
 *
 * Takes x, y, a maximum width and a source string. The string goes through
 * text_ellipsize_to_width, which copies it into a 128-byte stack buffer and cuts
 * it with an ellipsis if wider than the maximum, and the buffer is drawn at
 * (x, y) with text_draw.
 *
 * ROM: 0x800BE9A0 (72 bytes)
 * Native: the 128-byte frame buffer is a local array (nat_frame_local gives it its frame address for the callees that still take N64 addresses); the source
 * string is a typed pointer that is only passed on.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_buf.h"
#include "rom_calls.h"

void pp_text_draw_fitted(s16 x, s16 y, s16 max_width, const u8 *src);

void pp_text_draw_fitted(s16 x, s16 y, s16 max_width, const u8 *src)
{
    u8 buf[128];
    u32 buf_addr;

    memset(buf, 0, sizeof buf);
    buf_addr = nat_frame_local(buf, sizeof buf, 128, 0);
    text_ellipsize_to_width(buf_addr, nat_map_n64(src), max_width);
    text_draw(x, (s32)y, buf_addr);
    nat_local_release(buf);
}

PPRet pp_thunk_text_draw_fitted(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_text_draw_fitted((s16)a[0].v.i, (s16)a[1].v.i, (s16)a[2].v.i, (const u8 *)nat_ptr(a[3].v.i));
    return r;
}
const PPPortInfo pp_info_text_draw_fitted = { "text_draw_fitted", 0x800BE9A0u, "iiii", 'v', 32, pp_thunk_text_draw_fitted, 'g' };
