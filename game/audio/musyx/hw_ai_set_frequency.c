/*
 * hw_ai_set_frequency — MusyX hardware layer: changes the DAC rate.
 *
 * Calls pp_osAiSetFrequency(*frequency), stores the rate actually obtained at
 * 0x8003828C and writes it back through `frequency`.
 *
 * ROM: 0x80010D3C (56 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk.h"
#include "rom_calls.h"
s32 pp_osAiSetFrequency(u32 frequency);

void pp_hw_ai_set_frequency(u32 *frequency);

/* asks the AI for the rate in *frequency; the rate it actually runs at replaces the request in *frequency */
void pp_hw_ai_set_frequency(u32 *frequency)
{
    hw.ai_sample_rate = (u32)pp_osAiSetFrequency(*frequency);
    *frequency = hw.ai_sample_rate;
}

PPRet pp_thunk_hw_ai_set_frequency(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    u32 frequency = nt_rd32(a[0].v.i);
    pp_hw_ai_set_frequency(&frequency);
    nt_wr32(a[0].v.i, frequency);
    return r;
}
const PPPortInfo pp_info_hw_ai_set_frequency = { "hw_ai_set_frequency", 0x80010D3Cu, "i", 'v', 32, pp_thunk_hw_ai_set_frequency, 'g' };
