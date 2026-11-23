/*
 * strncmp — compares up to n bytes of two strings.
 *
 * Returns the difference of the bytes where the comparison stopped (a mismatch, a
 * terminator or the n-th byte). Returns 0 when n is 0.
 *
 * ROM: 0x800950AC (116 bytes)
 */
#include "native/types.h"

s32 pp_strncmp(const u8 *s1, const u8 *s2, u32 n);

s32 pp_strncmp(const u8 *s1, const u8 *s2, u32 n)
{
    if (n == 0)
        return 0;
    while (n > 1 && *s1 != 0 && *s1 == *s2) {
        s1++;
        s2++;
        n--;
    }
    return (s32)*s1 - (s32)*s2;
}
