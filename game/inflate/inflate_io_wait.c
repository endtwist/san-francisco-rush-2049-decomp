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
 */
#include "pp_rt.h"

u32 pp_inflate_io_wait(void);

u32 pp_inflate_io_wait(void)
{
    PP_FRAME(_fp, 8);
    {
        u32 fill;
        u32 next;
        while ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80035428u), pp_ai(_fp + 0), pp_ai(0)) == -1)
            {
            }
        if (pp_ld_s32(0x80035480u) == 1)
            {
                fill = 0x80085A50u;
                next = 0x80084A50u;
            }
        else
            {
                fill = 0x80084A50u;
                next = 0x80085A50u;
            }
        pp_call_v(0x800084E0u, "ii", "osInvalDCache", 2, pp_ai(fill), pp_ai(4096));
        (s32)pp_call_i(0x80008630u, "iiiiiii", "osPiStartDma", 7, pp_ai(0x80035488u), pp_ai(0), pp_ai(0), pp_ai(pp_ld_u32(0x800354A0u)), pp_ai(fill), pp_ai(4096), pp_ai(0x80035428u));
        pp_st_u32(0x800354A0u, pp_ld_u32(0x800354A0u) + 4096);
        pp_st_s32(0x80035480u, pp_ld_s32(0x80035480u) ^ 1);
        return next;
    }
}

PPRet pp_thunk_inflate_io_wait(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_inflate_io_wait();
    return r;
}
const PPPortInfo pp_info_inflate_io_wait = { "inflate_io_wait", 0x80004A10u, "", 'i', 32, pp_thunk_inflate_io_wait, 'g' };
