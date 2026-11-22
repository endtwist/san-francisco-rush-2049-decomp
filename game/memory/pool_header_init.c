/*
 * pool_header_init — fills in a pool header and builds its free list.
 *
 * Stores arg1 as the node memory (+12), arg3 as the node count (+4), arg2 as
 * the node size (+8) and arg4 as the doubly-linked flag (+0), then calls
 * pool_linked_list_init.
 *
 * ROM: 0x800B0550 (48 bytes)
 * Native: the header is a PoolHdr (as in pool_linked_list_init), called directly.
 */
#include "pp_rt.h"
#include "native/types.h"

typedef struct PoolNode PoolNode;
struct PoolNode { PoolNode *prev; PoolNode *next; };
typedef struct PoolHdr { u8 doubly; s32 count; s32 size; u8 *mem; PoolNode *active; PoolNode *free; } PoolHdr;

void pp_pool_linked_list_init(PoolHdr *p);
void pp_pool_header_init(PoolHdr *pool, u8 *mem, s32 size, s32 count, u8 doubly);

/* pool_header_init @ 0x800B0550 */
void pp_pool_header_init(PoolHdr *pool, u8 *mem, s32 size, s32 count, u8 doubly)
{
    pool->mem = mem;
    pool->count = count;
    pool->size = size;
    pool->doubly = doubly;
    pp_pool_linked_list_init(pool);
}
