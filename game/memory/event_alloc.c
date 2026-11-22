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
 *
 * dc-vary: 80110258=0FFFFFFE,801460F8=3,80146104=7; 80110258=0FFFFFFF,801460F8=3,80146104=7; 80110258=10000000,801460F8=3,80146104=7
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"

u32 pp_event_alloc(void);

/* event_alloc @ 0x800D18D8: the node is the heap record heap_800992AC_384; the list routine takes the header and the node by their
 * N64 address (registry call), and the node's address is the handle the function returns. */
u32 pp_event_alloc(void)
{
    u32 n64 = event_free_list.head;
    heap_800992AC_384 *node = (heap_800992AC_384 *)nat_obj_at(NAT_SID_heap_800992AC_384, n64);
    u32 shift = (u32)snd_handle.serial_shift & 31u;
    u32 mask = (u32)snd_handle.index_mask;

    list_remove(nat_map_n64(&unk_80149808), n64);
    node->busy = 0;
    node->handle = (snd_handle_80110254.event_serial << shift) | (node->handle & mask);
    if (snd_handle_80110254.event_serial >= (~mask >> ((shift + 1u) & 31u)))
        snd_handle_80110254.event_serial = 1;
    else
        snd_handle_80110254.event_serial = snd_handle_80110254.event_serial + 1;
    return n64;
}

PPRet pp_thunk_event_alloc(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_event_alloc();
    return r;
}
const PPPortInfo pp_info_event_alloc = { "event_alloc", 0x800D18D8u, "", 'i', 32, pp_thunk_event_alloc, 'g' };
