/*
 * event_alloc — takes an event node from the free list and gives it a new handle.
 *
 * Removes the head node of event_free_list and clears its busy flag. The node's handle is
 * rebuilt as (serial << shift) | (old handle & mask), with the shift snd_handle.serial_shift
 * and the mask snd_handle.index_mask, so the low bits keep identifying the node and the high
 * bits hold a serial. The serial counter snd_serials.event_serial then advances, wrapping
 * back to 1 once it reaches the largest value the shift leaves room for. Returns the node.
 * The free list must not be empty.
 *
 * ROM: 0x800D18D8 (164 bytes)
 *
 * dc-vary: 80110258=0FFFFFFE,801460F8=3,80146104=7; 80110258=0FFFFFFF,801460F8=3,80146104=7; 80110258=10000000,801460F8=3,80146104=7
 */
#include "native/types.h"
#include "native/nat_event.h"

EventNode *pp_event_alloc(void);

EventNode *pp_event_alloc(void)
{
    EventNode *node = event_free_list.head;
    u32 shift = (u32)snd_handle.serial_shift & 31u;
    u32 mask = (u32)snd_handle.index_mask;

    if (node == NULL)
        pp_fault("event_alloc: the free list is empty", 0);
    pp_list_remove((NatList *)&event_free_list, node);
    node->busy = 0;
    node->handle = (snd_serials.event_serial << shift) | (node->handle & mask);
    if (snd_serials.event_serial >= (~mask >> ((shift + 1u) & 31u)))
        snd_serials.event_serial = 1;
    else
        snd_serials.event_serial = snd_serials.event_serial + 1;
    return node;
}
