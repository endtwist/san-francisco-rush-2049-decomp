/*
 * hw_ai_thread — MusyX hardware layer: the audio interface (DAC) thread.
 *
 * Allocates a ring of 16 buffers of 768 bytes (24 if 0x80038290 is set,
 * halved when the rate is 22050 Hz or lower), clears it and queues the first
 * with osAiSetNextBuffer(). It then loops on the AI event queue: event 1
 * queues the next ring buffer, event 255 ends the thread; events are ignored
 * while the pause flag 0x80038291 is set.
 *
 * ROM: 0x80010A40 (552 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"

void pp_hw_ai_thread(u32 argument);

void pp_hw_ai_thread(u32 argument)
{
    PP_FRAME(_fp, 8);
    {
        s32 i;
        u32 stop;
        if (pp_ld_u8(0x80038290u) != 0)
            {
                pp_st_u16(0x80038292u, 24);
            }
        else
            {
                pp_st_u16(0x80038292u, 16);
            }
        if (pp_ld_u32(0x8003828Cu) <= 22050)
            {
                pp_st_u16(0x80038292u, (u16)(pp_ld_u16(0x80038292u) >> 1));
            }
        pp_st_u32(0x80038228u + 0 * 4u, pp_call_i(pp_ld_u32(0x80038018u), "ii", "indirect", 2, pp_ai((u32)(pp_ld_u16(0x80038292u) * 768)), pp_ai(128)));
        for (i = 1; i < pp_ld_u16(0x80038292u); i++)
            {
                pp_st_u32(0x80038228u + (u32)i * 4u, pp_ld_u32(0x80038228u + (u32)(i - 1) * 4u) + 768 * 1u);
            }
        rom_bzero(pp_ld_u32(0x80038228u + 0 * 4u), pp_ld_u16(0x80038292u) * 768);
        rom_osWritebackDCache(pp_ld_u32(0x80038228u + 0 * 4u), pp_ld_u16(0x80038292u) * 768);
        pp_st_u8(0x80038288u, 0);
        osAiSetNextBuffer(pp_ld_u32(0x80038228u + 0 * 4u), 768);
        stop = 0;
        do
            {
                rom_osRecvMesg(0x800381F8u, _fp + 0, 1);
                if (pp_ld_u8(0x80038291u) == 0)
                    {
                        switch ((s32)pp_ld_u8(pp_ld_u32(_fp + 0)))
                            {
                                case 1:
                                    pp_st_u8(0x80038288u, (u8)pp_rem_s32(pp_ld_u8(0x80038288u) + 1, pp_ld_u16(0x80038292u)));
                                osAiSetNextBuffer(pp_ld_u32(0x80038228u + pp_ld_u8(0x80038288u) * 4u), 768);
                                break;
                                case 255:
                                    stop = 1;
                                break;
                            }
                    }
            }
        while (stop == 0);
    }
}

PPRet pp_thunk_hw_ai_thread(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_ai_thread(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_hw_ai_thread = { "hw_ai_thread", 0x80010A40u, "i", 'v', 32, pp_thunk_hw_ai_thread, 'g' };
