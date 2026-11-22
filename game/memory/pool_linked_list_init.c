/*
 * pool_linked_list_init — builds a pool's free list.
 *
 * The pool header holds a doubly-linked flag (+0), the node count (+4), the
 * node size (+8), the node memory (+12), the active list (+16) and the free
 * list (+20). It clears the active list, sets the free list to the start of
 * the node memory, and chains the nodes through their first word so each one
 * points to the next and the last to 0.
 *
 * ROM: 0x800B04D0 (128 bytes)
 * Native: the header is a PoolHdr (typed active and free pointers, `mem` the node memory as bytes); a node is a PoolNode whose first member is
 * the link. The node memory of the game's pools is a table of records of many types, so the thunk gives the call a block of count * size host
 * bytes standing for it (nat_nb.h) and turns the links back into N64 words.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_nb.h"

typedef struct PoolNode PoolNode;
struct PoolNode { PoolNode *prev; PoolNode *next; };
typedef struct PoolHdr { u8 doubly; s32 count; s32 size; u8 *mem; PoolNode *active; PoolNode *free; } PoolHdr;

void pp_pool_linked_list_init(PoolHdr *p);

/* pool_linked_list_init @ 0x800B04D0: empty active list, free list = the node memory, node i points to node i + 1, the last one to NULL. */
void pp_pool_linked_list_init(PoolHdr *p)
{
    u8 *m = p->mem;
    s32 i;
    p->active = NULL;
    p->free = (PoolNode *)m;
    if (m != NULL) {
        for (i = 0; i < p->count - 1; i++)
            *(PoolNode **)(m + (size_t)i * (size_t)p->size) = (PoolNode *)(m + (size_t)(i + 1) * (size_t)p->size);
        *(PoolNode **)(m + (size_t)i * (size_t)p->size) = NULL;
    }
}
