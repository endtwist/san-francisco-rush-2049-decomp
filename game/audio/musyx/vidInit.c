/*
 * vidInit — MusyX synth: initialises the public voice id tables.
 *
 * Resets the id counter (vid_list.next_id), empties the sorted list of used
 * ids (vid_list.head) and links the 32 id nodes of vid_nodes into the free
 * list (vid_list.free_nodes).
 *
 * ROM: 0x8001E9B0 (240 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "musyx_native.h"

void pp_vidInit(void);

/* No ids used; the 32 id nodes chained into the free list. */
void pp_vidInit(void)
{
    VidNode *previous;
    s32 i;
    vid_list.next_id = 0;
    vid_list.head = NULL;
    vid_list.free_nodes = &vid_nodes[0];
    previous = NULL;
    for (i = 0; i < MX_COUNT(vid_nodes); i++) {
        vid_nodes[i].previous = previous;
        if (previous != NULL)
            previous->next = &vid_nodes[i];
        previous = &vid_nodes[i];
    }
    previous->next = NULL;
}
