/*
 * strcmp — compares two strings.
 *
 * Compares two strings byte by byte as unsigned values and returns the difference at
 * the first mismatch or at the terminator.
 *
 * ROM: 0x8008AD04 (68 bytes)
 */
#include "native/types.h"

s32 pp_strcmp(const u8 *s1, const u8 *s2);

s32 pp_strcmp(const u8 *s1, const u8 *s2)
{
    while (*s1 != 0 && *s1 == *s2) {
        s1++;
        s2++;
    }
    return (s32)*s1 - (s32)*s2;
}
