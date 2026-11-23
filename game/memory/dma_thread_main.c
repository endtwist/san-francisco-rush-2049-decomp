/*
 * dma_thread_main — body of the DMA-list thread.
 *
 * Creates the one-slot message queue of the DMA list (NAT_Q_DMA) and
 * clears the list-active flag, then loops forever: block on the
 * queue (a PI transfer finished), call dma_list_next, and when it reports the
 * list done (returns 0) clear the active flag and post a message to the
 * list's completion queue (dma_list_done). The argument is ignored.
 *
 * ROM: 0x8008AC74 (144 bytes)
 * dc-park: yes   (a thread main that never returns: a case ends at the first blocking osRecvMesg the recorded call log has no answer for)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_queues.h"

void pp_dma_thread_main(void *arg);
void pp_dma_message_handle(void);
s32 pp_dma_list_next(void);
extern OSMesgQueue *dma_list_done;   /* dma_list_next.c */

/* the work for one completed transfer: the next request of the list, or the end of the list */
void pp_dma_message_handle(void)
{
    if (pp_dma_list_next() == 0) {
        unk_80153F10.unk_0 = 0;
        osSendMesg(dma_list_done, NULL, OS_MESG_BLOCK);
    }
}

/* dma_thread_main @ 0x8008AC74 */
void pp_dma_thread_main(void *arg)
{
    (void)arg;
    nat_queue_create(NAT_Q_DMA);
    unk_80153F10.unk_0 = 0;
    for (; ; ) {
        osRecvMesg(nat_queue(NAT_Q_DMA), NULL, OS_MESG_BLOCK);
        pp_dma_message_handle();
    }
}

PPRet pp_thunk_dma_thread_main(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_dma_thread_main(NULL);
    return r;
}
const PPPortInfo pp_info_dma_thread_main = { "dma_thread_main", 0x8008AC74u, "i", 'v', 32, pp_thunk_dma_thread_main, 'g' };
