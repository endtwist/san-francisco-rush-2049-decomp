/*
 * dma_list_next — starts the next request of the current DMA list.
 *
 * The list descriptor is the model's pi_list: byte +0 active flag, u16 +2 request
 * count, u16 +4 index of the next request, +8 pointer to the request array
 * (12-byte entries: size at +0, source word at +4, RAM address at +8),
 * and dma_list_done, the list's completion queue. If requests remain, it advances the index and starts
 * a PI read (the loaders' cartridge read, then the completion message) for that
 * entry, completing into the DMA thread's queue, and returns 1. When the list
 * is exhausted it returns 0 without starting anything.
 *
 * The source word of a request is a SampleSource (nl_samplebank.h): a word inside the sample bank is a bank offset, which the cartridge read
 * serves at the bank's cartridge base plus that offset. Any other word (a sample whose directory word never received the bank's base: 0x100,
 * the codebook of sample 0) names no byte of the bank: no device answers the read and the destination is zero-filled.
 *
 * ROM: 0x8008ABE4 (144 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_queues.h"
#include "native/loaders/nl_samplebank.h"

int boot_res_pi_read_n64(u32 rom, void *dst, u32 len);   /* game/boot/boot_res.c: the cartridge read of the loaders into the game's memory block */
s32 pp_dma_list_next(void);

/* the completion queue of the running list (dma_list_start stores it; the DMA thread jams a message when the list is done) */
OSMesgQueue *dma_list_done;

/* the PI request record the completion message names (the original's OSIoMesg) */
static OSIoMesg pi_request;

/* dma_list_next @ 0x8008ABE4. Native: the active flag, the next index, the request count and the request array are the members of
 * pi_list (PiRequest entries: size, source word, RAM address). The DMA thread's queue receives the request record when it is
 * done, as osPiStartDma's completion does. */
s32 pp_dma_list_next(void)
{
    const PiRequest *request;
    NlSampleSource source;
    u32 index;

    if (pi_list.next < pi_list.count) {
        index = pi_list.next;
        pi_list.next = (u16)(index + 1);
        request = &pi_list.requests[index];
        pi_request.hdr.type = 0xB;
        pi_request.hdr.pri = 1;
        pi_request.hdr.retQueue = nat_queue(NAT_Q_DMA);
        pi_request.devAddr = request->src;
        pi_request.size = request->length;
        source = nl_sample_source_from_word(&nl_sample_bank, request->src);
        if (source.kind != SRC_BANK) {
            memset(nat_map_host(request->dst), 0, request->length);
        } else {
            u32 cart = nl_sample_bank.rom_base + source.offset;

            if (boot_res_pi_read_n64(cart, nat_map_host(request->dst), request->length) != 0)
                gc_fatal("dma_list_next: cartridge range 0x%06X..0x%06X (%u bytes) is not served", cart, cart + request->length, request->length);
        }
        osSendMesg(nat_queue(NAT_Q_DMA), &pi_request, OS_MESG_NOBLOCK);
        return 1;
    }
    return 0;
}
