/*
 * text_draw_fitted — draws a text string shortened to a maximum pixel width.
 *
 * Takes x, y, a maximum width and a source string. The string goes through
 * text_ellipsize_to_width, which copies it into a 128-byte stack buffer and cuts
 * it with an ellipsis if wider than the maximum, and the buffer is drawn at
 * (x, y) with text_draw.
 *
 * ROM: 0x800BE9A0 (72 bytes)
 * Native: the 128-byte buffer is a local array; text_ellipsize_to_width and text_draw take it and the source string as typed pointers.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#undef text_draw                   /* the native functions are called directly */
#undef text_ellipsize_to_width

void pp_text_draw_fitted(s16 x, s16 y, s16 max_width, const u8 *src);
void pp_text_draw(s16 x, s16 y, const u8 *object);
void pp_text_ellipsize_to_width(u8 *dst, const u8 *src, s16 maxWidth);

void pp_text_draw_fitted(s16 x, s16 y, s16 max_width, const u8 *src)
{
    u8 buf[128];

    memset(buf, 0, sizeof buf);
    pp_text_ellipsize_to_width(buf, src, max_width);
    pp_text_draw(x, y, buf);
}

PPRet pp_thunk_text_draw_fitted(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_text_draw_fitted((s16)a[0].v.i, (s16)a[1].v.i, (s16)a[2].v.i, (const u8 *)nat_ptr(a[3].v.i));
    return r;
}
const PPPortInfo pp_info_text_draw_fitted = { "text_draw_fitted", 0x800BE9A0u, "iiii", 'v', 32, pp_thunk_text_draw_fitted, 'g' };
