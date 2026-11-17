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

void pp_hw_dma_list_reset(void);

void pp_hw_dma_list_reset(void)
{
    {
        u32 value;
        value = pp_ld_u32(0x8003802Cu);
        pp_st_u32(0x8003803Cu, value & ~15u);
        pp_st_u32(0x80038038u, value);
        pp_st_u16(0x80038028u, 0);
    }
}

PPRet pp_thunk_hw_dma_list_reset(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_dma_list_reset();
    return r;
}
const PPPortInfo pp_info_hw_dma_list_reset = { "hw_dma_list_reset", 0x80011894u, "", 'v', 32, pp_thunk_hw_dma_list_reset, 'g' };
