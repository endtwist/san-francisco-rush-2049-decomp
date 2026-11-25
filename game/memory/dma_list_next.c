/*
 * dma_list_next — starts the next request of the current DMA list.
 *
 * The list descriptor is the model's pi_list: the active flag, the request count, the index of the
 * next request and the request array (entries of size, source word and RAM address),
 * and dma_list_done, the list's completion queue. If requests remain, it advances the index and starts
 * a PI read (the loaders' cartridge read, then the completion message) for that
 * entry, completing into the DMA thread's queue, and returns 1. The request record the completion message
 * names is pi_io_message, which keeps the destination and source words of the request (its other words, the
 * type, priority, queue and size, are the same for every request). When the list is exhausted it returns 0 without
 * starting anything.
 *
 * The source word of a request is a SampleSource (nl_samplebank.h): a word inside the sample bank is a bank offset, which the cartridge read
 * serves at the bank's cartridge base plus that offset. Any other word (a sample whose directory word never received the bank's base: 0x100,
 * the codebook of sample 0) names no byte of the bank: no device answers the read and the destination is zero-filled.
 *
 * ROM: 0x8008ABE4 (144 bytes)
 */
#include <string.h>
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_queues.h"
#include "native/loaders/nl_samplebank.h"

int boot_res_pi_read_n64(u32 rom, void *dst, u32 len);   /* game/boot/boot_res.c: the cartridge read of the loaders into the game's memory block */
s32 pp_dma_list_next(void);

s32 pp_dma_list_next(void)
{
    const PiRequest *request;
    NlSampleSource source;
    u32 index;

    if (pi_list.next < pi_list.count) {
        index = pi_list.next;
        pi_list.next = (u16)(index + 1);
        request = &pi_list.requests[index];
        pi_io_message.dram_addr = request->dst;
        pi_io_message.dev_addr = request->src;
        source = nl_sample_source_from_word(&nl_sample_bank, request->src);
        if (source.kind != SRC_BANK) {
            memset(nat_map_host(request->dst), 0, request->length);
        } else {
            u32 cart = nl_sample_bank.rom_base + source.offset;

            if (boot_res_pi_read_n64(cart, nat_map_host(request->dst), request->length) != 0)
                gc_fatal("dma_list_next: cartridge range 0x%06X..0x%06X (%u bytes) is not served", cart, cart + request->length, request->length);
        }
        osSendMesg(nat_queue(NAT_Q_DMA), &pi_io_message, OS_MESG_NOBLOCK);
        return 1;
    }
    return 0;
}
