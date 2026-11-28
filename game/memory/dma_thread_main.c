/*
 * dma_thread_main — body of the DMA-list thread.
 *
 * Creates the one-slot message queue of the DMA list (SERVICE_QUEUE_DMA) and
 * clears the list-active flag, then loops forever: block on the
 * queue (a PI transfer finished), call dma_list_next, and when it reports the
 * list done (returns 0) clear the active flag and post a message to the
 * list's completion queue (dma_list_done). The argument is ignored.
 *
 * ROM: 0x8008AC74 (144 bytes)
 */
#include "native/types.h"
#include "native/service_queues.h"

void pp_dma_thread_main(void *arg);
void pp_dma_message_handle(void);
s32 pp_dma_list_next(void);

/* the work for one completed transfer: the next request of the list, or the end of the list */
void pp_dma_message_handle(void)
{
    if (pp_dma_list_next() == 0) {
        pi_list.active = 0;
        osSendMesg(dma_list_done, NULL, OS_MESG_BLOCK);
    }
}

void pp_dma_thread_main(void *arg)
{
    (void)arg;
    service_queue_create(SERVICE_QUEUE_DMA);
    pi_list.active = 0;
    for (; ; ) {
        osRecvMesg(service_queue(SERVICE_QUEUE_DMA), NULL, OS_MESG_BLOCK);
        pp_dma_message_handle();
    }
}
