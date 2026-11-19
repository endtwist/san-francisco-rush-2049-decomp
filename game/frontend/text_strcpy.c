/*
 * text_strcpy — copies a text string, including its terminator.
 *
 * Handles both string kinds: a string starting with 0xFF is copied two bytes at a time up to and including the zero pair, any other as bytes up to
 * the zero byte. Returns the destination.
 *
 * ROM: 0x800BE6A4 (160 bytes)
 * Native: both strings are `u8 *` into contiguous windows of the bytes at their N64 addresses (native/nat_buf.h; one shared window when they overlap); the thunk writes the changed bytes back and returns the destination address.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_buf.h"

u8 *pp_text_strcpy(u8 *destination, const u8 *source);

u8 *pp_text_strcpy(u8 *destination, const u8 *source)
{
    u8 *out;
    const u8 *in;

    out = destination;
    in = source;
    if (*in == 255) {
        *out++ = *in++;
        while (in[0] != 0 || in[1] != 0) {
            *out++ = *in++;
            *out++ = *in++;
        }
        *out++ = 0;
        *out = 0;
    } else {
        while ((*out++ = *in++) != 0) {
        }
    }
    return destination;
}

PPRet pp_thunk_text_strcpy(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    NatWin2 w;
    u8 *dst, *src;
    nat_win2_open(&w, a[0].v.i, NAT_WIN, a[1].v.i, NAT_WIN, &dst, &src);
    (void)pp_text_strcpy(dst, src);
    nat_win2_close(&w);
    r.i = a[0].v.i;
    return r;
}
const PPPortInfo pp_info_text_strcpy = { "text_strcpy", 0x800BE6A4u, "ii", 'i', 32, pp_thunk_text_strcpy, 'g' };
