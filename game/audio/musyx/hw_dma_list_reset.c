/*
 * hw_dma_list_reset — MusyX hardware layer: empties the PI request list for
 * the next frame.
 *
 * Sets the request count (pi_request_count) to 0 and points the allocation cursor
 * (counter) at the start of the list, with handle holding the same
 * address rounded down to a multiple of 16.
 *
 * ROM: 0x80011894 (44 bytes)
 */
#include "native/types.h"
#include "native/nat_heap.h"
#include "musyx.h"


void hw_dma_list_reset(void)
{
    dcache_hint_counter = pi_requests;   /* the hint cursor at the first request */
    handle = pi_requests != NULL ? heap_payload_origin(pi_requests) & ~15u : 0u;   /* the dirty-line mark: the original's address of the line of the first request (a value) */
    pi_request_count = 0;
}
