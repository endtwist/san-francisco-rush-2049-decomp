/*
 * hw_ai_set_frequency — MusyX hardware layer: changes the DAC rate.
 *
 * Calls pp_osAiSetFrequency(*frequency), stores the rate actually obtained at
 * hw.ai_sample_rate and writes it back through `frequency`.
 *
 * ROM: 0x80010D3C (56 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
s32 pp_osAiSetFrequency(u32 frequency);

void pp_hw_ai_set_frequency(u32 *frequency);

/* asks the AI for the rate in *frequency; the rate it actually runs at replaces the request in *frequency */
void pp_hw_ai_set_frequency(u32 *frequency)
{
    hw.ai_sample_rate = (u32)pp_osAiSetFrequency(*frequency);
    *frequency = hw.ai_sample_rate;
}
