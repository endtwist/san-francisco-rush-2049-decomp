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
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

void pp_hw_dma_list_reset(void);

void pp_hw_dma_list_reset(void)
{
    u32 value;
    value = nat_map_n64(pi_requests);
    handle = value & ~15u;
    dcache_hint_counter = value;
    pi_request_count = 0;
}
