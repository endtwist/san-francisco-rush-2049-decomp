/*
 * memset — C library memset.
 *
 * Host copy of the byte-matched C, running on the RDRAM mirror, for the routine at 0x80002790.
 *
 * ROM: 0x80002790  memset (libc)
 * Native: a byte pointer; the thunk copies the bytes into a buffer (nat_buf.h) and writes the changed bytes back.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_buf.h"

u8 *pp_memset(u8 *dest, s32 c, u32 n);

/* Sets n bytes at dest to the low byte of c; returns dest. (The ROM version stores whole words once aligned when c is 0; the bytes written are the same.) */
u8 *pp_memset(u8 *dest, s32 c, u32 n)
{
    u8 *p = dest;
    while (n-- > 0)
        *p++ = (u8)c;
    return dest;
}

PPRet pp_thunk_memset(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    u32 n = a[2].v.i;
    u8 *orig, *dest = nb_load(a[0].v.i, n, &orig);
    pp_memset(dest, (s32)a[1].v.i, n);
    nb_store(a[0].v.i, dest, orig, n);
    nb_free(dest); free(orig);
    r.i = a[0].v.i;
    return r;
}
const PPPortInfo pp_info_memset = { "memset", 0x80002790u, "iii", 'i', 32, pp_thunk_memset, 'g' };
