/*
 * vidInit — MusyX synth: initialises the public voice id tables.
 *
 * Resets the id counter (0x80050A4C), empties the sorted list of used ids
 * (0x80050C50) and links the 32 16-byte id nodes from 0x80050A50 into the
 * free list (0x80050C54).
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

PPRet pp_thunk_vidInit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_vidInit();
    return r;
}
const PPPortInfo pp_info_vidInit = { "vidInit", 0x8001E9B0u, "", 'v', 32, pp_thunk_vidInit, 'g' };
