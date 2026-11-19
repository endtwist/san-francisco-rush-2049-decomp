/*
 * pool_header_init — fills in a pool header and builds its free list.
 *
 * Stores arg1 as the node memory (+12), arg3 as the node count (+4), arg2 as
 * the node size (+8) and arg4 as the doubly-linked flag (+0), then calls
 * pool_linked_list_init.
 *
 * ROM: 0x800B0550 (48 bytes)
 * Native: the header is a PoolHdr (as in pool_linked_list_init); the thunk presents the header's words as a host record that the callee's
 * address reads through (nb_sync writes it to the state when its address is handed on).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_nb.h"
#include "rom_calls.h"

typedef struct PoolNode PoolNode;
struct PoolNode { PoolNode *prev; PoolNode *next; };
typedef struct PoolHdr { u8 doubly; s32 count; s32 size; u8 *mem; PoolNode *active; PoolNode *free; } PoolHdr;

void pp_pool_header_init(PoolHdr *pool, u8 *mem, s32 size, s32 count, u8 doubly);

/* pool_header_init @ 0x800B0550 */
void pp_pool_header_init(PoolHdr *pool, u8 *mem, s32 size, s32 count, u8 doubly)
{
    pool->mem = mem;
    pool->count = count;
    pool->size = size;
    pool->doubly = doubly;
    pool_linked_list_init(nat_map_n64(pool));
}

static u32 pool_header_pa;   /* the N64 address of the header the thunk stands in for */

static void pool_header_sync(void *shadow)
{
    const PoolHdr *p = (const PoolHdr *)shadow;
    u32 pa = pool_header_pa;
    nb_put_u32(pa + 12, p->mem != NULL ? nat_map_n64(p->mem) : 0);
    nb_put_u32(pa + 4, (u32)p->count);
    nb_put_u32(pa + 8, (u32)p->size);
    nb_put_u32(pa, (nb_get_u32(pa) & 0x00FFFFFFu) | ((u32)p->doubly << 24));
}

PPRet pp_thunk_pool_header_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    PoolHdr *p = (PoolHdr *)calloc(1, sizeof *p);
    pool_header_pa = a[0].v.i;
    nb_register(p, a[0].v.i, 24);
    nb_sync(p, pool_header_sync);
    pp_pool_header_init(p, a[1].v.i ? (u8 *)nat_ptr(a[1].v.i) : NULL, (s32)a[2].v.i, (s32)a[3].v.i, (u8)a[4].v.i);
    pool_header_sync(p);
    nb_free(p);
    return r;
}
const PPPortInfo pp_info_pool_header_init = { "pool_header_init", 0x800B0550u, "iiiii", 'v', 32, pp_thunk_pool_header_init, 'g' };
