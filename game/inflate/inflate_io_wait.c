/*
 * inflate_io_wait — double-buffered ROM read for the LZSS/inflate decoder.
 *
 * Starts a 4096-byte PI DMA from the cartridge offset gLzssSrc into one of the two
 * 4 KB read windows, the one the toggle gLzssToggle selects (window 1 when the toggle is 1,
 * window 0 otherwise), then advances the source offset by 4096, flips the toggle and returns
 * the other window, which the previous call filled and the caller can read now.
 *
 * The PI DMA of the host is a synchronous read (gc_pi_read, as osPiStartDma of the platform does
 * it): the previous transfer has completed when the next one starts, so the original's wait for
 * its completion message has nothing to wait for.
 *
 * ROM: 0x80004A10 (236 bytes)
 */
#include "native/types.h"

#define LZSS_WINDOW_BYTES 4096u

u8 *pp_inflate_io_wait(void);

static u8 lzss_window[2][LZSS_WINDOW_BYTES];   /* the two read windows of the decoder */

u8 *pp_inflate_io_wait(void)
{
    u8 *fill;
    u8 *next;

    if (gLzssToggle == 1) {
        fill = lzss_window[1];
        next = lzss_window[0];
    } else {
        fill = lzss_window[0];
        next = lzss_window[1];
    }
    if (gc_pi_read(gLzssSrc & 0x0FFFFFFFu, fill, LZSS_WINDOW_BYTES) != 0)
        gc_fatal("inflate_io_wait: ROM 0x%08X unresolved", gLzssSrc);
    gLzssSrc += LZSS_WINDOW_BYTES;
    gLzssToggle ^= 1;
    return next;
}
