/*
 * memset — C library memset.
 *
 * Registry thunk of the native routine (game/native/nat_lib.h), for the ROM routine at 0x80002790: the bytes and words the arguments name on the
 * RDRAM mirror are copied to host buffers, the native routine runs on them and the changed ones are written back. Glue the integrator deletes.
 *
 * ROM: 0x80002790  memset (libc)
 * Native: a byte pointer; the thunk copies the bytes into a buffer (nat_nb.h) and writes the changed bytes back.
 */
#include "pp_registry.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_nb.h"
#include "native/nat_lib.h"

PPRet pp_thunk_memset(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    u32 n = a[2].v.i;
    u8 *orig, *dest = nb_load(a[0].v.i, n, &orig);
    nat_memset(dest, (s32)a[1].v.i, n);
    nb_unregister(dest);
    nb_store(a[0].v.i, dest, orig, n);
    nb_free(dest); free(orig);
    r.i = a[0].v.i;
    return r;
}
const PPPortInfo pp_info_memset = { "memset", 0x80002790u, "iii", 'i', 32, pp_thunk_memset, 'g' };
