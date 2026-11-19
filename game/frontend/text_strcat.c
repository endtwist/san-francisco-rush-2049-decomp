/*
 * text_strcat — appends a text string to another.
 *
 * If either string starts with 0xFF the result is a two-byte string (a one-byte operand is widened); otherwise it is a plain byte append. Uses a
 * 256-byte stack buffer for the widening. Returns the destination.
 *
 * ROM: 0x800BE4F0 (436 bytes)
 * Native: both strings are `u8 *` into contiguous windows of the bytes at their N64 addresses (native/nat_buf.h; one shared window when they overlap); the thunk writes the changed bytes back and returns the destination address. The 256-byte frame buffer of the original is a local array; a one-byte destination longer than 255 characters, which overran that buffer, is cut at 255.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_buf.h"

u8 *pp_text_strcat(u8 *destination, const u8 *source);

u8 *pp_text_strcat(u8 *destination, const u8 *source)
{
    u8 buffer[256];     /* the 256-byte frame buffer of the original, which widens a one-byte destination in place */
    u8 *ret;
    u8 *out;
    const u8 *in;
    u32 n;

    ret = destination;
    out = destination;
    in = source;
    if (*destination == 255 || *source == 255) {
        if (*destination == 255) {
            out++;
            while (out[0] != 0 || out[1] != 0) {
                out += 2;
            }
        } else {
            /* a one-byte destination: keep it in the buffer (at most 255 characters: the original wrote past its frame buffer beyond that), then rewrite it two bytes per character */
            for (n = 0; n != 255 && (buffer[n] = ret[n]) != 0; n++) {
            }
            buffer[n] = 0;
            *destination++ = 255;
            out = destination;
            for (n = 0; buffer[n] != 0; n++) {
                *out++ = 0;
                *out++ = buffer[n];
            }
        }
        if (*source == 255) {
            in++;
            while (in[0] != 0 || in[1] != 0) {
                *out++ = *in++;
                *out++ = *in++;
            }
        } else {
            while (*in) {
                *out++ = 0;
                *out++ = *in++;
            }
        }
        *out++ = 0;
        *out = 0;
    } else {
        while (*out) {
            out++;
        }
        while ((*out++ = *in++) != 0) {
        }
    }
    return ret;
}

PPRet pp_thunk_text_strcat(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    NatWin2 w;
    u8 *dst, *src;
    nat_win2_open(&w, a[0].v.i, NAT_WIN, a[1].v.i, NAT_WIN, &dst, &src);
    (void)pp_text_strcat(dst, src);
    nat_win2_close(&w);
    r.i = a[0].v.i;
    return r;
}
const PPPortInfo pp_info_text_strcat = { "text_strcat", 0x800BE4F0u, "ii", 'i', 32, pp_thunk_text_strcat, 'g' };
