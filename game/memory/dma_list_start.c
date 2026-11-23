/*
 * dma_list_start — starts a DMA list.
 *
 * If `count` (the request count) is non-zero it fills pi_list: request array `requests`,
 * count `count`, next index 0 and the active flag set to 1; the completion queue `done`
 * becomes dma_list_done. It then calls dma_list_next to start the first request. Always
 * returns 1.
 *
 * ROM: 0x8010FD1C (68 bytes)
 */
#include "native/types.h"

s32 pp_dma_list_next(void);
s32 pp_dma_list_start(const PiRequest *requests, s32 count, OSMesgQueue *done);
extern OSMesgQueue *dma_list_done;   /* dma_list_next.c */

s32 pp_dma_list_start(const PiRequest *requests, s32 count, OSMesgQueue *done)
{
    if (count != 0) {
        pi_list.requests = (PiRequest *)requests;
        pi_list.count = (u16)count;
        dma_list_done = done;
        pi_list.next = 0;
        pi_list.active = 1;
        pp_dma_list_next();
    }
    return 1;
}
