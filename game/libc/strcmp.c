/*
 * strcmp — C library strcmp.
 *
 * Compares two strings byte by byte as unsigned values and returns the difference at
 * the first mismatch or at the terminator.
 *
 * ROM: 0x8008AD04 (68 bytes)
 * Native: two byte pointers; the thunk copies the strings into buffers (nat_nb.h).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_nb.h"

s32 pp_strcmp(const u8 *s1, const u8 *s2);

/* Difference of the bytes (unsigned) where the strings first differ or the first one ends. */
s32 pp_strcmp(const u8 *s1, const u8 *s2)
{
    while (*s1 != 0 && *s1 == *s2) {
        s1++;
        s2++;
    }
    return (s32)*s1 - (s32)*s2;
}
