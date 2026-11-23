/*
 * inflate_io_wait — double-buffered ROM read for the LZSS/inflate decoder.
 *
 * Starts a 4096-byte PI DMA from the cartridge offset gLzssSrc into one of the two
 * 4 KB read windows, the one the toggle gLzssToggle selects (window 1 when the toggle is 1,
 * window 0 otherwise), then advances the source offset by 4096, flips the toggle and returns
 * the other window, which the previous call filled and the caller can read now.
 *
 * ROM: 0x80004A10 (236 bytes)
 * Native: gLzssSrc is the cartridge offset of the next block and gLzssToggle the buffer selector (both model members). The two windows are
 * host arrays (the ROM's 0x80084A50 and 0x80085A50). The PI DMA of the host is a synchronous read (gc_pi_read, as osPiStartDma of the
 * platform does it): the previous transfer has completed when the next one starts, so the original's wait for its completion message has
 * nothing to wait for. Never called in the 22 sessions.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk.h"

#define LZSS_WINDOW_BYTES 4096u
#define LZSS_WINDOW_0 0x80084A50u   /* the windows' addresses in the N64 image (the thunk's side only) */
#define LZSS_WINDOW_1 0x80085A50u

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

PPRet pp_thunk_inflate_io_wait(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    u32 fill_n64 = gLzssToggle == 1 ? LZSS_WINDOW_1 : LZSS_WINDOW_0;
    u8 *next = pp_inflate_io_wait();
    const u8 *filled = next == lzss_window[0] ? lzss_window[1] : lzss_window[0];
    u32 i;

    for (i = 0; i < LZSS_WINDOW_BYTES; i++)
        nt_wr8(fill_n64 + i, filled[i]);
    r.i = next == lzss_window[0] ? LZSS_WINDOW_0 : LZSS_WINDOW_1;
    return r;
}
const PPPortInfo pp_info_inflate_io_wait = { "inflate_io_wait", 0x80004A10u, "", 'i', 32, pp_thunk_inflate_io_wait, 'g' };
