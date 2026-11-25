/*
 * nat_memset -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The bytes the call fills are read through the address accessors into a buffer registered in the address map (the destination may run across the
 * end of a member into the next global or the bytes no member holds: the original fills image bytes, one after the other); the function runs on the
 * buffer and the changed bytes go back through the accessors.
 */
#include "native/types.h"
#include "native/nat_nb.h"

void *nat_memset(void *dst, s32 c, u32 n);

static PPRet dc_thunk_nat_memset(const PPArg *a)
{
    PPRet r;
    u32 n = a[2].v.i;
    u8 *orig, *dest;

    memset(&r, 0, sizeof r);
    dest = nb_load(a[0].v.i, n, &orig);
    nat_memset(dest, (s32)a[1].v.i, n);
    nb_unregister(dest);
    nb_store(a[0].v.i, dest, orig, n);
    nb_free(dest);
    free(orig);
    r.i = a[0].v.i;
    return r;
}
const PPPortInfo dc_info_nat_memset = { "memset", 0x80002790u, "iii", 'i', 32, dc_thunk_nat_memset, 'g' };
