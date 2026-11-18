/*
 * strncpy — C library strncpy.
 *
 * Copies up to n bytes of the string at arg1 to arg0, stopping after the terminator,
 * and zero-fills the rest of the n bytes. Returns arg0.
 *
 * ROM: 0x80092DCC (96 bytes)
 * Native: two byte pointers; the thunk copies the source (at most n bytes) and the n destination bytes into buffers (nat_buf.h).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_buf.h"

u8 *pp_strncpy(u8 *dest, const u8 *src, u32 n);

/* Copies the string `src` to `dest` up to its NUL or n bytes, then fills the rest of the n bytes with NULs; returns dest. */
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

PPRet pp_thunk_strncpy(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    u32 n = a[2].v.i, ls = nb_strlen(a[1].v.i) + 1;
    u8 *orig, *dest = nb_load(a[0].v.i, n, &orig), *src = nb_load(a[1].v.i, ls < n ? ls : n, NULL);
    r.i = (u32)(pp_strncpy(dest, src, n) - dest) + a[0].v.i;
    nb_store(a[0].v.i, dest, orig, n);
    nb_free(dest); free(orig); nb_free(src);
    return r;
}
const PPPortInfo pp_info_strncpy = { "strncpy", 0x80092DCCu, "iii", 'i', 32, pp_thunk_strncpy, 'g' };
