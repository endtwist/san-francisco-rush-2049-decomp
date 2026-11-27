/*
 * hw_sample_cache_init — MusyX hardware layer: builds the sample streaming
 * cache.
 *
 * Allocates `count` lines of 0x600 bytes (invalidated with osInvalDCache)
 * and `count` nodes, empties the used list (sample_cache_oldest to
 * sample_cache_newest) and links all nodes into the free list
 * (sample_cache_free), each pointing at its line.
 *
 * The nodes are heap records: node i is the SampleCacheLine made at the node block's address + i * 24 (nat_obj_new), wherever the block lands (the
 * voice count moves it; heap_free of the block drops them). sample_cache_lines, node 0, is the block's address (hw_sample_cache_free frees it).
 *
 * ROM: 0x800123A8 (628 bytes)
 */
#include "musyx_hooks.h"
#include "native/types.h"
#include "native/nat.h"
#include "musyx_native.h"
#include "native/nat_table.h"
#include "musyx.h"


/* the sample cache: `count` nodes chained in index order (free list), each owning 1536 bytes of one buffer */
void hw_sample_cache_init(u16 count)
{
    s32 i;
    SampleCacheLine *node;
    SampleCacheLine *last;
    void *block;
    sample_cache_buffers = mx_alloc((u32)(count * 1536), 0);
    block = mx_alloc(count * 24u, 0);
    sample_cache_lines = NAT_TABLE_NEW(SampleCacheLine, block, 0, 24u);   /* node 0, written even for no nodes */
    sample_cache_oldest = NULL;
    sample_cache_newest = NULL;
    sample_cache_free = sample_cache_lines;
    sample_cache_lines->prev_node = NULL;
    sample_cache_lines->buffer = sample_cache_buffers;
    last = sample_cache_lines;
    for (i = 1; i < count; i++) {
        node = NAT_TABLE_NEW(SampleCacheLine, block, i, 24u);
        last->next_node = node;
        node->prev_node = last;
        node->buffer = sample_cache_buffers + i * 1536;
        last = node;
    }
    last->next_node = NULL;
}
