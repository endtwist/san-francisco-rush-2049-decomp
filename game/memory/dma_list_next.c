/*
 * dma_list_next — starts the next request of the current DMA list.
 *
 * The list descriptor is the model's unk_80153F10: byte +0 active flag, u16 +2 request
 * count, u16 +4 index of the next request, +8 pointer to the request array
 * (12-byte entries: size at +0, cartridge address at +4, RAM address at +8),
 * and dma_list_done, the list's completion queue. If requests remain, it advances the index and starts
 * a PI read (the loaders' cartridge read, then the completion message) for that
 * entry, completing into the DMA thread's queue, and returns 1. When the list
 * is exhausted it returns 0 without starting anything.
 *
 * A request whose source word is not in the cartridge segment (top nibble not 0xB) reads nothing: its destination is zero-filled.
 *
 * ROM: 0x8008ABE4 (144 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_queues.h"

int boot_res_pi_read_n64(u32 rom, void *dst, u32 len);   /* game/boot/boot_res.c: the cartridge read of the loaders into the game's memory block */
s32 pp_dma_list_next(void);

/* the completion queue of the running list (dma_list_start stores it; the DMA thread jams a message when the list is done) */
OSMesgQueue *dma_list_done;

/* the PI request record the completion message names (the original's OSIoMesg) */
static OSIoMesg pi_request;

/* dma_list_next @ 0x8008ABE4. Native: active / next index are unk_80153F10, the request count unk_80153F12, the request array the
 * pointer unk_80153F18 (PiRequest entries). The PI read is the loaders' cartridge read of the request's range (the cartridge offset
 * is the low 28 bits of the address), and the DMA thread's queue receives the request record when it is done, as osPiStartDma's
 * completion does. Entries are PiRequest records: size, cartridge address, RAM address. */
s32 pp_dma_list_next(void)
{
    const PiRequest *request;
    u32 index;

    if (unk_80153F10.unk_4 < unk_80153F12) {
        index = unk_80153F10.unk_4;
        unk_80153F10.unk_4 = (u16)(index + 1);
        request = &unk_80153F18[index];
        pi_request.hdr.type = 0xB;
        pi_request.hdr.pri = 1;
        pi_request.hdr.retQueue = nat_queue(NAT_Q_DMA);
        pi_request.devAddr = request->src;
        pi_request.size = request->length;
        if ((request->src & 0xF0000000u) != 0xB0000000u) {
            /* a source word that names no cartridge address (a sample whose directory word never received the bank's base, 0x100 for the
             * codebook of sample 0): no device answers the read, the destination reads as zeros */
            memset(nat_map_host(request->dst), 0, request->length);
        } else if (boot_res_pi_read_n64(request->src & 0x0FFFFFFFu, nat_map_host(request->dst), request->length) != 0)
            gc_fatal("dma_list_next: cartridge range 0x%06X..0x%06X (%u bytes) is not served", request->src & 0x0FFFFFFFu,
                     (request->src & 0x0FFFFFFFu) + request->length, request->length);
        osSendMesg(nat_queue(NAT_Q_DMA), &pi_request, OS_MESG_NOBLOCK);
        return 1;
    }
    return 0;
}
