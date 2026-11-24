/*
 * pp_pool_header_init -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The entry the registry thunk was, rebuilt for the harness: the marshalling of the native parameters by hand.
 */
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_nb.h"
#include "native/nat_pool.h"
#include "entries/pp_pool_linked_list_init.c"

void pp_pool_header_init(PoolHdr *pool, u8 *mem, s32 size, s32 count, u8 doubly, size_t node_stride);

static PPRet dc_thunk_pp_pool_header_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    u32 pa = a[0].v.i;
    nb_put_u32(pa + 12, a[1].v.i);
    nb_put_u32(pa + 4, a[3].v.i);
    nb_put_u32(pa + 8, a[2].v.i);
    nb_put_u32(pa, (nb_get_u32(pa) & 0x00FFFFFFu) | ((u32)(u8)a[4].v.i << 24));
    PPArg init_arg;
    memset(&init_arg, 0, sizeof init_arg);
    init_arg.k = 'i';
    init_arg.v.i = pa;
    dc_thunk_pp_pool_linked_list_init(&init_arg);
    return r;
}
const PPPortInfo dc_info_pp_pool_header_init = { "pool_header_init", 0x800B0550u, "iiiii", 'v', 32, dc_thunk_pp_pool_header_init, 'g' };