/*
 * pp_pool_linked_list_init -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The entry the registry thunk was, rebuilt for the harness: the marshalling of the native parameters by hand.
 */
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_nb.h"
#include "native/nat_pool.h"

void pp_pool_linked_list_init(PoolHdr *p, size_t node_stride);

static PPRet dc_thunk_pp_pool_linked_list_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    u32 pa = a[0].v.i;
    u32 m = nb_get_u32(pa + 12);
    s32 count = (s32)nb_get_u32(pa + 4), size = (s32)nb_get_u32(pa + 8), i, nodes;
    PoolHdr p;
    u8 *block = NULL;
    memset(&p, 0, sizeof p);
    p.count = count; p.size = size;
    nodes = count > 0 ? count : 1;
    if (m != 0) {
        if (size < 8 || size > 0x10000 || (u64)nodes * (u64)size > 0x1000000u) pp_fault("pool_linked_list_init: node block", m);
        block = (u8 *)calloc((size_t)nodes, (size_t)size);
        nb_register(block, m, (u32)nodes * (u32)size);
        p.mem = block;
    }
    pp_pool_linked_list_init(&p, (size_t)size);
    nb_put_u32(pa + 16, 0);
    nb_put_u32(pa + 20, m);
    if (block != NULL) {
        for (i = 0; i < nodes; i++) {
            u8 *link = *(u8 **)(block + (size_t)i * (size_t)size);
            nb_put_u32(m + (u32)i * (u32)size, link != NULL ? m + (u32)(link - block) : 0);
        }
        nb_free(block);
    }
    return r;
}
const PPPortInfo dc_info_pp_pool_linked_list_init = { "pool_linked_list_init", 0x800B04D0u, "i", 'v', 32, dc_thunk_pp_pool_linked_list_init, 'g' };