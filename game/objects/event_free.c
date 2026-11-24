/*
 * event_free — moves a list entry into the active list.
 *
 * Masks the entry's handle with snd_handle.index_mask. If the entry is active it is first removed from event_list and the flag cleared. It is then
 * inserted into event_free_list, before that list's element with the same handle, and the busy flag is set to 1.
 *
 * ROM: 0x80098874 (100 bytes)
 *
 * Native: the entry is an event node (EventNode: handle, busy, active); the two list operations are the
 * event list helpers of nat_event.h on the list headers of the model (as in event_post).
 */
#include "native/nat_event.h"

void pp_event_free(EventNode *ev);

void pp_event_free(EventNode *ev)
{
    ev->handle = (u32)((s32)ev->handle & snd_handle.index_mask);
    if (ev->active != 0) {
        pp_list_remove((NatList *)&event_list, ev);
        ev->active = 0;
    }
    pp_list_insert_before((NatList *)&event_free_list, ev, event_free_list.head);
    ev->busy = 1;
}
