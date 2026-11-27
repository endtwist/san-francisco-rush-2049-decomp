/*
 * memchr — C library memchr.
 *
 * Registry thunk of the native routine (game/native/nat_lib.h), for the ROM routine at 0x80002730: the bytes and words the arguments name on the
 * RDRAM mirror are copied to host buffers, the native routine runs on them and the changed ones are written back. Glue the integrator deletes.
 *
 * ROM: 0x80002730  memchr (libc)
 * Native: a byte pointer; the thunk copies the searched bytes into a buffer (nat_nb.h) and turns the found pointer back into an address.
 */
#include "pp_registry.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_nb.h"
#include "native/nat_lib.h"

#define MEMCHR_CHUNK 4096u

PPRet pp_thunk_memchr(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    u32 addr = a[0].v.i;
    u32 count = a[2].v.i;                       /* unsigned: the search ends at the first match, or faults where the state ends */
    u32 off = 0;
    while (off < count) {
        u32 n = count - off < MEMCHR_CHUNK ? count - off : MEMCHR_CHUNK;
        u8 *src = nb_load(addr + off, n, NULL);
        const u8 *found = (const u8 *)nat_memchr(src, a[1].v.i, n);
        if (found != NULL) {
            r.i = addr + off + (u32)(found - src);
            nb_free(src);
            return r;
        }
        nb_free(src);
        off += n;
    }
    return r;
}
const PPPortInfo pp_info_memchr = { "memchr", 0x80002730u, "iii", 'i', 32, pp_thunk_memchr, 'g' };
