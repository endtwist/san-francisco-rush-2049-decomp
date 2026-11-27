/*
 * hw_codebook_cache_init — MusyX hardware layer: builds the ADPCM codebook
 * cache.
 *
 * Allocates `count` CodebookNodes and `count` 256-byte codebook buffers (the buffer
 * area is not invalidated: native memory has no data cache, the original's osInvalDCache has no effect), links the nodes into a doubly
 * linked free list (codebook_free, each node pointing at its own buffer)
 * and empties the active list (codebook_active).
 *
 * The nodes are heap records: node i is the CodebookNode made at the block's address + i * 20 (nat_obj_new), wherever the block lands (the voice count
 * and the rate move it; heap_free of the block drops them). codebook_nodes, node 0, is the block's address (hw_codebook_cache_free frees it).
 *
 * ROM: 0x80011F60 (604 bytes)
 * The allocation is resource_alloc_init (the service hook: musyx_hooks.h).
 */
#include "musyx_hooks.h"
#include "native/types.h"
#include "native/nat.h"
#include "musyx_native.h"
#include "native/nat_table.h"
#include "musyx.h"


/* the ADPCM codebook cache: `count` nodes chained in index order (free list), each owning 256 bytes of one buffer */
void hw_codebook_cache_init(s32 count)
{
    s32 i;
    CodebookNode *node;
    CodebookNode *last;
    void *block = mx_alloc((u32)count * 20u, 0);
    codebook_nodes = NAT_TABLE_NEW(CodebookNode, block, 0, 20u);    /* the original writes node 0 even for no nodes */
    codebook_buffers = mx_alloc((u32)(count * 256), 0);
    codebook_active = NULL;
    codebook_free = codebook_nodes;
    codebook_nodes->buffer = codebook_buffers;
    codebook_nodes->previous = NULL;
    last = codebook_nodes;
    for (i = 1; i < count; i++) {
        node = NAT_TABLE_NEW(CodebookNode, block, i, 20u);
        node->previous = last;
        last->next = node;
        node->buffer = codebook_buffers + i * 256;
        last = node;
    }
    last->next = NULL;
    codebook_cache_handle = 0;
}
