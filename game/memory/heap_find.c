/*
 * heap_find — returns the heap that contains an address.
 *
 * Walks the chain of heaps starting at the default heap and returns the last heap whose range
 * [first block, end) contains the payload, or NULL if none does (heap_of_payload).
 *
 * ROM: 0x80095F8C (76 bytes)
 */
#include "native/types.h"
#include "native/heap.h"

Heap *pp_heap_find(const void *payload);

Heap *pp_heap_find(const void *payload)
{
    return heap_of_payload(payload);
}
