/*
 * inflate_io_wait — double-buffered ROM read for the LZSS/inflate decoder.
 *
 * Starts a 4096-byte PI DMA from the cartridge offset gLzssSrc into one of the two
 * 4 KB read windows inflate_window[0..1] (the original's 0x80084A50 and 0x80085A50), the one the toggle
 * gLzssToggle selects (window 1 when the toggle is 1, window 0 otherwise), then advances the source
 * offset by 4096, flips the toggle and returns the other window, which the previous call filled and
 * the caller can read now.
 *
 * First it takes the previous transfer's completion message from the PI queue (boot_pi_queue, the
 * original's 0x80035428), retrying the no-block receive until one is there; the request record of
 * the transfer is the decoder's own (lzss_request, the original's 0x80035488). The platform's
 * osPiStartDma (native/nat_hw.c) reads the cartridge at once and posts the completion message.
 *
 * ROM: 0x80004A10 (236 bytes)
 */
#include "native/types.h"
#include "native/nat_platform.h"
#include "native/nat_hw.h"

OSMesgQueue *boot_pi_queue(void);   /* boot/boot_spine.c: the inflate input window DMA completion queue (ROM: 0x80035428) */

#define LZSS_WINDOW_BYTES 4096u
_Static_assert(sizeof inflate_window[0].bytes == LZSS_WINDOW_BYTES, "an LZSS read window is one InflateWindow");

u8 *pp_inflate_io_wait(void);

static OSIoMesg lzss_request;   /* the PI request record of the window transfer (platform state) */

u8 *pp_inflate_io_wait(void)
{
    OSMesgQueue *queue = boot_pi_queue();
    OSMesg done;
    u8 *fill;
    u8 *next;

    while (osRecvMesg(queue, &done, OS_MESG_NOBLOCK) == -1) {
    }
    if (gLzssToggle == 1) {
        fill = inflate_window[1].bytes;
        next = inflate_window[0].bytes;
    } else {
        fill = inflate_window[0].bytes;
        next = inflate_window[1].bytes;
    }
    osInvalDCache(fill, LZSS_WINDOW_BYTES);
    (void)osPiStartDma(&lzss_request, 0, OS_READ, gLzssSrc, fill, LZSS_WINDOW_BYTES, queue);
    gLzssSrc += LZSS_WINDOW_BYTES;
    gLzssToggle ^= 1;
    return next;
}
