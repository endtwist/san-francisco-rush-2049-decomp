/*
 * hw_sample_cache_init — MusyX hardware layer: builds the sample streaming
 * cache.
 *
 * Allocates `count` lines of 0x600 bytes (invalidated with osInvalDCache)
 * and `count` 24-byte nodes, empties the used list (0x80038354 to
 * 0x80038358) and links all nodes into the free list at 0x8003835C, each
 * pointing at its line.
 *
 * ROM: 0x800123A8 (628 bytes)
 * dc-direct: 0x8010FC80=memory/resource_alloc_init.c   (the service hook: musyx_hooks.h)
 */
#include <stdlib.h>
#include "pp_rt.h"
#include "musyx_hooks.h"
#include "native/types.h"
#include "musyx_native.h"

u32 hw_sample_nodes_block;                   /* the heap block of the node array (hw_sample_cache_free frees it) */

void pp_hw_sample_cache_init(u16 count);

/* the sample cache: `count` 24-byte nodes chained in index order (free list), each owning 1536 bytes of one buffer */
void pp_hw_sample_cache_init(u16 count)
{
    s32 i;
    heap_8010FC80_6144 *nodes;
    MX_CHECK_COUNT(count, audio_cache_nodes);
    unk_8003834C = mx_alloc((u32)(count * 1536), 0);
    hw_sample_nodes_block = mx_alloc(count * 24u, 0);                 /* the heap block the original takes (its place in the heap stays); the nodes are a host array */
    unk_80038350 = (heap_8010FC80_6144 *)calloc((size_t)count, sizeof(heap_8010FC80_6144));
    tail = NULL;
    head_038358 = NULL;
    unk_8003835C = unk_80038350;
    nodes = (heap_8010FC80_6144 *)unk_80038350;
    nodes[0].prev_node = NULL;
    nodes[0].unk_14 = unk_8003834C;
    for (i = 1; i < count; i++) {
        nodes[i - 1].next_node = &nodes[i];
        nodes[i].prev_node = &nodes[i - 1];
        nodes[i].unk_14 = unk_8003834C + (u32)(i * 1536) * 1u;
    }
    nodes[i - 1].next_node = NULL;
}
