/*
 * hw_ai_set_frequency — MusyX hardware layer: changes the DAC rate.
 *
 * Calls osAiSetFrequency(*frequency), stores the rate actually obtained at
 * 0x8003828C and writes it back through `frequency`.
 *
 * ROM: 0x80010D3C (56 bytes)
 */
#include "pp_rt.h"

void pp_hw_ai_set_frequency(u32 frequency);

void pp_hw_ai_set_frequency(u32 frequency)
{
    {
        pp_st_u32(0x8003828Cu, (u32)(s32)pp_call_i(0x8000BF00u, "i", "osAiSetFrequency", 1, pp_ai(pp_ld_u32(frequency))));
        pp_st_u32(frequency, pp_ld_u32(0x8003828Cu));
    }
}

PPRet pp_thunk_hw_ai_set_frequency(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_ai_set_frequency(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_hw_ai_set_frequency = { "hw_ai_set_frequency", 0x80010D3Cu, "i", 'v', 32, pp_thunk_hw_ai_set_frequency, 'g' };
