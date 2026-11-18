/*
 * strcat — C library strcat.
 *
 * Appends the string at arg1 (with its terminator) to the end of the string at arg0
 * and returns arg0.
 *
 * ROM: 0x800A4770 (80 bytes)
 * Native: two byte pointers; the thunk copies the strings into buffers (nat_buf.h) and writes the changed bytes back.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_buf.h"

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

PPRet pp_thunk_strcat(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    u32 dlen = nb_strlen(a[0].v.i), slen = nb_strlen(a[1].v.i);
    u8 *orig, *dest = nb_load(a[0].v.i, dlen + slen + 1, &orig), *src = nb_load(a[1].v.i, slen + 1, NULL);
    r.i = (u32)(pp_strcat(dest, src) - dest) + a[0].v.i;
    nb_store(a[0].v.i, dest, orig, dlen + slen + 1);
    nb_free(dest); free(orig); nb_free(src);
    return r;
}
const PPPortInfo pp_info_strcat = { "strcat", 0x800A4770u, "ii", 'i', 32, pp_thunk_strcat, 'g' };
