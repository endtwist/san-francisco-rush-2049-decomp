/*
 * pak_str_decode — converts Controller Pak font codes to a string.
 *
 * Takes `len` pak codes from `in`, drops trailing codes 0 and 15, and
 * maps the rest through the table of 256 halfwords at 0x8011EAEC. If any
 * code is above 65 the output is the 0xFF marker followed by two bytes
 * (high, low) per character and two zero bytes; otherwise it is one byte
 * per character and a zero. Embedded 0 codes become 15 first.
 *
 * ROM: 0x800A1644 (716 bytes)
 *
 * Native: `in` and `out` are byte runs the caller owns. The ROM routine staged the codes in the free part of its 104-byte frame (72 bytes) and
 * wrote past it for a longer string; the staging only renames the codes, so the native function maps each code straight from `in` (the
 * result is the same for every length, 0 to 255). The table is pak.char_table. The function returns the number of bytes it wrote (the ROM
 * routine returns nothing; its callers ignore the register), which the thunk writes back.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk.h"

#define PAK_MAX_CODES 255   /* the length is a byte */
#define PAK_DECODED_BYTES (1 + 2 * PAK_MAX_CODES + 2)   /* the widest output */
#define PAK_CODE_SPACE 15   /* the code a 0 code stands for, and the code trailing padding is dropped by */
#define PAK_CODE_WIDE_ABOVE 65

u32 pp_pak_str_decode(u8 *out, const u8 *in, u8 len);

/* the code the table is indexed by: an embedded 0 is the space code */
static u8 code_of(u8 raw)
{
    return raw == 0 ? PAK_CODE_SPACE : raw;
}

u32 pp_pak_str_decode(u8 *out, const u8 *in, u8 len)
{
    s32 count = len;
    s32 i;
    s32 wide = 0;
    u8 *dst = out;

    while (count > 0 && (in[count - 1] == 0 || in[count - 1] == PAK_CODE_SPACE)) {
        count--;
    }
    for (i = count - 1; i >= 0; i--) {
        if (code_of(in[i]) > PAK_CODE_WIDE_ABOVE) {
            wide = 1;
        }
    }
    if (wide) {
        *dst++ = 255;
        for (i = 0; i < count; i++) {
            *dst++ = (u8)(pak.char_table[code_of(in[i])] >> 8);
            *dst++ = (u8)(pak.char_table[code_of(in[i])] & 255);
        }
        *dst++ = 0;
        *dst++ = 0;
    } else {
        for (i = 0; i < count; i++) {
            dst[i] = (u8)pak.char_table[code_of(in[i])];
        }
        dst[i] = 0;
        dst += i + 1;
    }
    return (u32)(dst - out);
}

PPRet pp_thunk_pak_str_decode(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    u8 in[PAK_MAX_CODES];
    u8 out[PAK_DECODED_BYTES];
    u8 len = (u8)a[2].v.i;
    u32 i, n;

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
