/*
 * pool.h -- the free-list pools of the game (game/memory/pool_*.c) on typed pointers.
 *
 * A pool is a header and a block of `count` nodes of `size` bytes. Every node starts with two links: `prev` (the word at +0) and, for a
 * doubly-linked pool, `next` (the word at +4). The free nodes are chained through `prev`. A pool header record of the native model that
 * has this member order (u8 doubly, s32 count, s32 size, node memory, active, free: `SkidPool`) is passed as a PoolHdr, and its node
 * records, whose first two members are the two links, as PoolNode (the layout is checked where the model's record is cast).
 */
#ifndef NATIVE_POOL_H
#define NATIVE_POOL_H
#include <stddef.h>
#include "native/types.h"

typedef struct PoolNode PoolNode;
struct PoolNode { PoolNode *prev; PoolNode *next; };

typedef struct PoolHdr {
    u8 doubly;                  /* 1: doubly linked (the nodes use `next`) */
    s32 count;                  /* nodes in the pool */
    s32 size;                   /* bytes per node on the N64 */
    u8 *mem;                    /* the node memory */
    PoolNode *active;           /* the last node in use */
    PoolNode *free;             /* the first free node */
} PoolHdr;

/* node_stride: the bytes between two nodes of `mem` as native memory (the size of the model's node record; `size` is the N64 stride) */
void pp_pool_linked_list_init(PoolHdr *pool, size_t node_stride);
void pp_pool_header_init(PoolHdr *pool, u8 *mem, s32 size, s32 count, u8 doubly, size_t node_stride);
void pp_pool_node_remove(PoolHdr *pool, PoolNode *node);
#endif
