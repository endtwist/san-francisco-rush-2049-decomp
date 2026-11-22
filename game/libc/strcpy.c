/*
 * strcpy — C library strcpy.
 *
 * Copies the string at arg1 including its terminator to arg0 and returns arg0.
 *
 * ROM: 0x800A473C (52 bytes)
 * Native: two byte pointers; the thunk copies the source into a buffer and writes the changed destination bytes back (nat_nb.h).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_nb.h"

u8 *pp_strcpy(u8 *dest, const u8 *src);

/* Copies the string `src` including its NUL to `dest`; returns dest. */
u8 *pp_strcpy(u8 *dest, const u8 *src)
{
    u8 *d = dest;
    while ((*d++ = *src++) != 0) {
    }
    return dest;
}
