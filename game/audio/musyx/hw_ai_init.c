/*
 * hw_ai_init — MusyX hardware layer: starts the audio interface driver.
 *
 * Creates the AI event queue (0x800381F8, 4 messages) and registers it for
 * OS_EVENT_AI, sets the DAC rate with osAiSetFrequency(*frequency) and
 * writes the rate actually obtained both to 0x8003828C and back through
 * `frequency`. Then allocates a 1 KB stack through the allocation callback
 * (0x80038018) and creates and starts hw_ai_thread at priority 122.
 *
 * ROM: 0x80010C68 (212 bytes)
 */
#include "pp_rt.h"

void pp_hw_ai_init(u32 frequency);

void pp_hw_ai_init(u32 frequency)
{
    {
        pp_st_u8(0x80038220u, 1);
        pp_call_v(0x80006A00u, "iii", "osCreateMesgQueue", 3, pp_ai(0x800381F8u), pp_ai(0x80038210u), pp_ai(4));
        pp_call_v(0x80006E10u, "iii", "osSetEventMesg", 3, pp_ai(6), pp_ai(0x800381F8u), pp_ai(0x80038220u));
        pp_st_u32(0x8003828Cu, (u32)(s32)pp_call_i(0x8000BF00u, "i", "osAiSetFrequency", 1, pp_ai(pp_ld_u32(frequency))));
        pp_st_u32(frequency, pp_ld_u32(0x8003828Cu));
        pp_st_u32(0x800381F0u, pp_call_i(pp_ld_u32(0x80038018u), "ii", "indirect", 2, pp_ai(1024), pp_ai(128)));
        pp_call_v(0x80006F30u, "iiiiii", "osCreateThread", 6, pp_ai(0x80038040u), pp_ai(0), pp_ai(0x80010A40u), pp_ai(0), pp_ai(pp_ld_u32(0x800381F0u) + 1024 * 1u), pp_ai(122));
        pp_call_v(0x80007080u, "i", "osStartThread", 1, pp_ai(0x80038040u));
    }
}

PPRet pp_thunk_hw_ai_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_ai_init(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_hw_ai_init = { "hw_ai_init", 0x80010C68u, "i", 'v', 32, pp_thunk_hw_ai_init, 'g' };
