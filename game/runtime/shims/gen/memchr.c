/*
 * memchr — C library memchr.
 *
 * Registry thunk of the native routine (game/native/nat_lib.h), for the ROM routine at 0x80002730: the bytes and words the arguments name on the
 * RDRAM mirror are copied to host buffers, the native routine runs on them and the changed ones are written back. Glue the integrator deletes.
 *
 * ROM: 0x80002730  memchr (libc)
 * Native: a byte pointer; the thunk copies the searched bytes into a buffer (nat_nb.h) and turns the found pointer back into an address.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_nb.h"
#include "native/nat_lib.h"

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
    found = (const u8 *)nat_memchr(src, a[1].v.i, count);
    r.i = found != NULL ? a[0].v.i + (u32)(found - src) : 0;
    nb_free(src);
    return r;
}
const PPPortInfo pp_info_memchr = { "memchr", 0x80002730u, "iii", 'i', 32, pp_thunk_memchr, 'g' };
