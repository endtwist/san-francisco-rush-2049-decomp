/*
 * strcat — appends one string to another.
 *
 * Appends `src` (with its terminator) to the end of the string in `dest`
 * and returns `dest`.
 *
 * ROM: 0x800A4770 (80 bytes)
 */
#include "native/types.h"

u8 *pp_strcat(u8 *dest, const u8 *src);

u8 *pp_strcat(u8 *dest, const u8 *src)
{
    u8 *end = dest;
    while (*end != 0)
        end++;
    while ((*end++ = *src++) != 0) {
    }
    return dest;
}
