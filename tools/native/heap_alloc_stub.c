/* tools/native/heap_alloc_stub.c -- heap_alloc / heap_alloc_top (game/memory/heap_alloc.c, heap_alloc_top.c) for the core tests (core_tests.sh) that link
 * the native heap (game/native/heap.c) without the game's memory functions: the payload of the block the native allocator hands out. */
#include "native/heap.h"

static void *payload_of(Heap *heap, u32 origin)
{
    Heap *h = heap != NULL ? heap : heap_default();
    return heap_place(h, origin - h->origin);
}

void *pp_heap_alloc(Heap *heap, u32 size) { return payload_of(heap, heap_alloc_addr(heap, size)); }
void *pp_heap_alloc_top(Heap *heap, u32 size) { return payload_of(heap, heap_alloc_top_addr(heap, size)); }
