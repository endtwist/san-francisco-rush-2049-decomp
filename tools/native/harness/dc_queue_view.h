/*
 * dc_queue_view.h -- the platform queues of the native game that the original kept in words of the image (declared in the glue unit of the function by
 * `dc-include`, called by `dc-pre`; defined in state_native.c).
 *
 *   dc_dma_queue_view   the completion queue of the DMA list thread (NAT_Q_DMA, the original's queue at 0x80153E68): the host queue is made as the DMA
 *                       thread creates it; the final export (dc_native_export_final) writes its queued count into the image word the recording touched
 */
#ifndef DC_QUEUE_VIEW_H
#define DC_QUEUE_VIEW_H
void dc_dma_queue_view(void);
#endif
