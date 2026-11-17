/*
 * event_alloc — takes an event node from the free list and gives it a new handle.
 *
 * Removes the head node of the free list at 0x80149808 and clears its busy byte
 * (+12). The node's handle word (+8) is rebuilt as (serial << shift) | (old
 * handle & mask), with the shift from 0x801460F8 and the mask from 0x80146104,
 * so the low bits keep identifying the node and the high bits hold a serial.
 * The serial counter (0x80110258) then advances, wrapping back to 1 once it
 * reaches the largest value the shift leaves room for. Returns the node. The
 * free list must not be empty.
 *
 * ROM: 0x800D18D8 (164 bytes)
 */
#include "pp_rt.h"

u32 pp_event_alloc(void);

/* event_alloc @ 0x800D18D8 */
u32 pp_event_alloc(void)
{
    {
        u32 node = pp_ld_u32(0x80149808u + 8 /*List16.head*/);
        pp_call_v(0x8009211Cu, "ii", "list_remove", 2, pp_ai(0x80149808u), pp_ai(node));
        pp_st_u8(node + 12 /*Node16.busy*/, 0);
        pp_st_u32(node + 8 /*Node16.value*/, (pp_ld_u32(0x80110258u) << (pp_ld_u32(0x801460F8u) & 31)) | (pp_ld_u32(node + 8 /*Node16.value*/) & pp_ld_u32(0x80146104u)));
        if (pp_ld_u32(0x80110258u) >= (~pp_ld_u32(0x80146104u) >> ((pp_ld_u32(0x801460F8u) + 1) & 31)))
            pp_st_u32(0x80110258u, 1);
        else
            pp_st_u32(0x80110258u, pp_ld_u32(0x80110258u) + 1);
        return node;
    }
}

PPRet pp_thunk_event_alloc(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_event_alloc();
    return r;
}
const PPPortInfo pp_info_event_alloc = { "event_alloc", 0x800D18D8u, "", 'i', 32, pp_thunk_event_alloc, 'g' };
