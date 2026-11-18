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
#include "state.h"
#include "rom_calls.h"
#include "records.h"

u32 pp_event_alloc(void);

/* event_alloc @ 0x800D18D8 */
u32 pp_event_alloc(void)
{
    {
        u32 node = LD(event_free_list.head);
        list_remove(0x80149808u, node);
        STR(heap_800992AC_384, node, busy, 0);
        STR(heap_800992AC_384, node, handle, (LD(snd_handle.event_serial) << (pp_ld_u32(0x801460F8u) & 31)) | (LDR(heap_800992AC_384, node, handle) & pp_ld_u32(0x80146104u)));
        if (LD(snd_handle.event_serial) >= (~pp_ld_u32(0x80146104u) >> ((pp_ld_u32(0x801460F8u) + 1) & 31)))
            ST(snd_handle.event_serial, 1);
        else
            ST(snd_handle.event_serial, LD(snd_handle.event_serial) + 1);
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
