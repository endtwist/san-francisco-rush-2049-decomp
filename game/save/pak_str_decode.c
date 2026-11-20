/*
 * pak_str_decode — converts Controller Pak font codes to a string.
 *
 * Takes `len` pak codes from `in`, drops trailing codes 0 and 15, and
 * maps the rest through the table of 256 halfwords at 0x8011EAEC. If any
 * code is above 65 the output is the 0xFF marker followed by two bytes
 * (high, low) per character and two zero bytes; otherwise it is one byte
 * per character and a zero. Embedded 0 codes become 15 first. The codes
 * are staged in a 32-byte area of the ROM's 104-byte stack frame.
 *
 * Native: `in` and `out` are byte runs the caller owns; the function gets them as pointers (the thunk reads the codes into a buffer and
 * writes the output bytes back), the staging area is a 32-byte local and the table is pak.char_table. More than 32 codes is a fault (the
 * original wrote past its staging area into the rest of its frame). The decoder returns the number of bytes it wrote; pp_pak_str_decode
 * has none to return.
 *
 * ROM: 0x800A1644 (716 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk.h"

void pp_pak_str_decode(u8 *out, const u8 *in, u8 len);
static u32 str_decode(u8 *out, const u8 *in, u8 len);

static u32 str_decode(u8 *out, const u8 *in, u8 len)
{
    u8 buf[32];
    s32 i;
    s32 wide = 0;
    u8 *dst = out;

    if (len > sizeof buf) {
        pp_fault("pak_str_decode: more than 32 codes", len);
    }
    for (i = len - 1; i >= 0; i--) {
        if (in[i] != 0 && in[i] != 15) {
            break;
        }
    }
    len = (u8)(i + 1);
    for (; i >= 0; i--) {
        if (in[i] == 0) {
            buf[i] = 15;
        } else {
            buf[i] = in[i];
            if (buf[i] > 65) {
                wide = 1;
            }
        }
    }
    if (wide) {
        *dst++ = 255;
        for (i = 0; i < len; i++) {
            *dst++ = (u8)(pak.char_table[buf[i]] >> 8);
            *dst++ = (u8)(pak.char_table[buf[i]] & 255);
        }
        *dst++ = 0;
        *dst++ = 0;
    } else {
        for (i = 0; i < len; i++) {
            dst[i] = (u8)pak.char_table[buf[i]];
        }
        dst[i] = 0;
        dst += i + 1;
    }
    return (u32)(dst - out);
}

void pp_pak_str_decode(u8 *out, const u8 *in, u8 len)
{
    (void)str_decode(out, in, len);
}

PPRet pp_thunk_pak_str_decode(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    u8 in[32];
    u8 out[80];
    u8 len = (u8)a[2].v.i;
    u32 i, n;

    if (len > sizeof in) {
        pp_fault("pak_str_decode: more than 32 codes", len);
    }
    for (i = 0; i < len; i++) {
        in[i] = nt_rd8(a[1].v.i + i);
    }
    n = str_decode(out, in, len);
    for (i = 0; i < n; i++) {
        nt_wr8(a[0].v.i + i, out[i]);
    }
    return r;
}
const PPPortInfo pp_info_pak_str_decode = { "pak_str_decode", 0x800A1644u, "iii", 'v', 32, pp_thunk_pak_str_decode, 'g' };
