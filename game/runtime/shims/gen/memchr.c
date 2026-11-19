/*
 * memchr — C library memchr.
 *
 * Host copy of the byte-matched C, running on the RDRAM mirror, for the routine at 0x80002730.
 *
 * ROM: 0x80002730  memchr (libc)
 * Native: a byte pointer; the thunk copies the searched bytes into a buffer (nat_buf.h) and turns the found pointer back into an address.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_buf.h"

const u8 *pp_memchr(const u8 *src, u32 c, s32 count);

/* The first of the `count` bytes at src that equals c (compared as an unsigned word, so c above 255 never matches), or NULL. */
const u8 *pp_memchr(const u8 *src, u32 c, s32 count)
{
    const u8 *p = src;
    while (count--) {
        if (*p == c)
            return p;
        p++;
    }
    return NULL;
}

PPRet pp_thunk_memchr(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    s32 count = (s32)a[2].v.i;
    u32 n = count > 0 ? (u32)count : 0;
    u8 *src;
    const u8 *found;
    if (count < 0)
        pp_fault("memchr: negative count", (u32)count);
    src = nb_load(a[0].v.i, n, NULL);
    found = pp_memchr(src, a[1].v.i, count);
    r.i = found != NULL ? a[0].v.i + (u32)(found - src) : 0;
    nb_free(src);
    return r;
}
const PPPortInfo pp_info_memchr = { "memchr", 0x80002730u, "iii", 'i', 32, pp_thunk_memchr, 'g' };
