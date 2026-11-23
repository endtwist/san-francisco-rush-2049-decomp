/*
 * pak_str_decode — converts Controller Pak font codes to a string.
 *
 * Takes `len` pak codes from `in`, drops trailing codes 0 and 15, and
 * maps the rest through the table of 256 halfwords at 0x8011EAEC. If any
 * code is above 65 the output is the 0xFF marker followed by two bytes
 * (high, low) per character and two zero bytes; otherwise it is one byte
 * per character and a zero. Embedded 0 codes become 15 first. The codes
 * are staged in the free part of the ROM's 104-byte stack frame (+0x20 .. +0x68: 72 bytes).
 *
 * Native: `in` and `out` are byte runs the caller owns; the function gets them as pointers (the thunk reads the codes into a buffer and
 * writes the output bytes back), the staging area is a 72-byte local (the frame's free part) and the table is pak.char_table. More than 72 codes is a fault (the
 * original wrote past its frame into its caller's). The function returns the number of bytes it wrote (the ROM routine returns nothing; its callers ignore the register), which the thunk writes back.
 *
 * ROM: 0x800A1644 (716 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk.h"

#define PAK_STAGE_CODES 72   /* the free bytes of the ROM routine's stack frame (+0x20 .. +0x68) */
#define PAK_DECODED_BYTES (1 + 2 * PAK_STAGE_CODES + 2)   /* the widest output */

u32 pp_pak_str_decode(u8 *out, const u8 *in, u8 len);

u32 pp_pak_str_decode(u8 *out, const u8 *in, u8 len)
{
    u8 buf[PAK_STAGE_CODES];
    s32 i;
    s32 wide = 0;
    u8 *dst = out;

    if (len > sizeof buf) {
        pp_fault("pak_str_decode: more than 72 codes", len);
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

PPRet pp_thunk_pak_str_decode(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    u8 in[PAK_STAGE_CODES];
    u8 out[PAK_DECODED_BYTES];
    u8 len = (u8)a[2].v.i;
    u32 i, n;

    if (len > sizeof in) {
        pp_fault("pak_str_decode: more than 72 codes", len);
    }
    for (i = 0; i < len; i++) {
        in[i] = nt_rd8(a[1].v.i + i);
    }
    n = pp_pak_str_decode(out, in, len);
    for (i = 0; i < n; i++) {
        nt_wr8(a[0].v.i + i, out[i]);
    }
    return r;
}
const PPPortInfo pp_info_pak_str_decode = { "pak_str_decode", 0x800A1644u, "iii", 'v', 32, pp_thunk_pak_str_decode, 'g' };
