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
#include "state.h"
#include "rom_calls.h"

void pp_hw_ai_init(u32 frequency);

void pp_hw_ai_init(u32 frequency)
{
    {
        pp_st_u8(0x80038220u, 1);
        rom_osCreateMesgQueue(0x800381F8u, 0x80038210u, 4);
        rom_osSetEventMesg(6, 0x800381F8u, 0x80038220u);
        pp_st_u32(0x8003828Cu, (u32)osAiSetFrequency(pp_ld_u32(frequency)));
        pp_st_u32(frequency, LD(g_hw.ai_sample_rate));
        pp_st_u32(0x800381F0u, pp_call_i(LD(g_hw.alloc_fn), "ii", "indirect", 2, pp_ai(1024), pp_ai(128)));
        osCreateThread(0x80038040u, 0, 0x80010A40u, 0, pp_ld_u32(0x800381F0u) + 1024 * 1u, 122);
        osStartThread(0x80038040u);
    }
}

PPRet pp_thunk_hw_ai_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_ai_init(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_hw_ai_init = { "hw_ai_init", 0x80010C68u, "i", 'v', 32, pp_thunk_hw_ai_init, 'g' };
