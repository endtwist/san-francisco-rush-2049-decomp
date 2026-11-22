/*
 * hw_dma_list_reset — MusyX hardware layer: empties the PI request list for
 * the next frame.
 *
 * Sets the request count (0x80038028) to 0 and points the allocation cursor
 * (0x80038038) at the start of the list, with 0x8003803C holding the same
 * address rounded down to 16 bytes.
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
    value = nat_map_n64(recs);
    handle = value & ~15u;
    counter = value;
    nrec = 0;
}
