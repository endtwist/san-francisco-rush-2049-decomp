/*
 * strcat — C library strcat.
 *
 * Appends the string at arg1 (with its terminator) to the end of the string at arg0
 * and returns arg0.
 *
 * ROM: 0x800A4770 (80 bytes)
 * Native: two byte pointers; the thunk copies the strings into buffers (nat_nb.h) and writes the changed bytes back.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_nb.h"

u8 *pp_strcat(u8 *dest, const u8 *src);

/* Appends the string `src` (with its NUL) after the string in `dest`; returns dest. */
u8 *pp_strcat(u8 *dest, const u8 *src)
{
    u8 *end = dest;
    while (*end != 0)
        end++;
    while ((*end++ = *src++) != 0) {
    }
    return dest;
}
