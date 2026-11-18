/*
 * strcpy — C library strcpy.
 *
 * Copies the string at arg1 including its terminator to arg0 and returns arg0.
 *
 * ROM: 0x800A473C (52 bytes)
 * Native: two byte pointers; the thunk copies the source into a buffer and writes the changed destination bytes back (nat_buf.h).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_buf.h"

u8 *pp_strcpy(u8 *dest, const u8 *src);

/* Copies the string `src` including its NUL to `dest`; returns dest. */
u8 *pp_strcpy(u8 *dest, const u8 *src)
{
    u8 *d = dest;
    while ((*d++ = *src++) != 0) {
    }
    return dest;
}

PPRet pp_thunk_strcpy(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    u32 n = nb_strlen(a[1].v.i) + 1;
    u8 *orig, *dest = nb_load(a[0].v.i, n, &orig), *src = nb_load(a[1].v.i, n, NULL);
    r.i = (u32)(pp_strcpy(dest, src) - dest) + a[0].v.i;
    nb_store(a[0].v.i, dest, orig, n);
    nb_free(dest); free(orig); nb_free(src);
    return r;
}
const PPPortInfo pp_info_strcpy = { "strcpy", 0x800A473Cu, "ii", 'i', 32, pp_thunk_strcpy, 'g' };
