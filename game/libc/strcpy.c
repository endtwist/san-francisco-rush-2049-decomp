/*
 * strcpy — copies a string.
 *
 * Copies `src` including its terminator to `dest` and returns `dest`.
 *
 * ROM: 0x800A473C (52 bytes)
 */
#include "native/types.h"

u8 *pp_strcpy(u8 *dest, const u8 *src);

u8 *pp_strcpy(u8 *dest, const u8 *src)
{
    u8 *d = dest;
    while ((*d++ = *src++) != 0) {
    }
    return dest;
}
