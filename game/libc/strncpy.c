/*
 * strncpy — copies up to n bytes of a string.
 *
 * Copies `src` to `dest`, stopping after the terminator, and zero-fills the rest of the
 * n bytes. Returns `dest`.
 *
 * ROM: 0x80092DCC (96 bytes)
 */
#include "native/types.h"

u8 *pp_strncpy(u8 *dest, const u8 *src, u32 n);

u8 *pp_strncpy(u8 *dest, const u8 *src, u32 n)
{
    u8 *d = dest;
    while (n > 0) {
        u8 c = *src++;
        *d++ = c;
        n--;
        if (c == 0)
            break;
    }
    while (n > 0) {
        *d++ = 0;
        n--;
    }
    return dest;
}
