/*
 * inflate_io_wait — double-buffered ROM read for the LZSS/inflate decoder.
 *
 * Polls message queue 0x80035428 until the previous DMA has completed, then
 * starts a 4096-byte PI DMA from the ROM source pointer at 0x800354A0 into
 * a buffer, invalidating that buffer's data cache first. The buffer is
 * 0x80085A50 when the toggle at 0x80035480 is 1 and 0x80084A50 otherwise.
 * It then advances the source pointer by 4096, flips the toggle and returns
 * the address of the other buffer, which the previous call filled and the
 * caller can read now.
 *
 * ROM: 0x80004A10 (236 bytes)
 * Native: gLzssSrc is the cartridge offset of the next block and gLzssToggle the buffer selector (both model members). The two
 * 4 KB buffers are fixed RAM areas outside the model, handed to the DMA and to the caller by address (the callees stay ROM-address
 * calls); the message the queue returns is not read, it goes to a message slot of the file (the thunk gives it the stack address of the original's frame
 * while the callee is still a ROM-address call). Never called in the 22 sessions.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk_buf.h"
#include "rom_calls.h"

u32 pp_inflate_io_wait(void);

static u32 io_message;   /* the message slot of the queue wait, written by osRecvMesg and not read */

u32 pp_inflate_io_wait(void)
{
    u32 fill;
    u32 next;

    while (rom_osRecvMesg(0x80035428u, nat_map_n64(&io_message), 0) == -1) {
    }
    if (gLzssToggle == 1) {
        fill = 0x80085A50u;
        next = 0x80084A50u;
    } else {
        fill = 0x80084A50u;
        next = 0x80085A50u;
    }
    rom_osInvalDCache(fill, 4096);
    rom_osPiStartDma(0x80035488u, 0, 0, gLzssSrc, fill, 4096, 0x80035428u);
    gLzssSrc += 4096;
    gLzssToggle ^= 1;
    return next;
}

PPRet pp_thunk_inflate_io_wait(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    nat_alias_add(&io_message, 1, (pp_sp - 8u) & ~7u);
    r.i = pp_inflate_io_wait();
    nat_alias_end();
    return r;
}
const PPPortInfo pp_info_inflate_io_wait = { "inflate_io_wait", 0x80004A10u, "", 'i', 32, pp_thunk_inflate_io_wait, 'g' };
