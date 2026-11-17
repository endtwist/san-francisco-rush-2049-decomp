/*
 * sndConvertTicks — MusyX: converts the tick count stored at `value` in
 * place into a 24.8 time, using the tick rate of voice state `state`
 * (synthGetTicksPerSecond()).
 *
 * ROM: 0x8001E940 (96 bytes)
 */
#include "pp_rt.h"

void pp_sndConvertTicks(u32 value, u32 state);

void pp_sndConvertTicks(u32 value, u32 state)
{
    {
        u32 rate;
        rate = pp_call_i(0x80019AA8u, "i", "synthGetTicksPerSecond", 1, pp_ai(state));
        pp_st_u32(value, (pp_div_u32(pp_ld_u32(value) << 16, rate) * 1000u) >> 5);
    }
}

PPRet pp_thunk_sndConvertTicks(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_sndConvertTicks(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_sndConvertTicks = { "sndConvertTicks", 0x8001E940u, "ii", 'v', 32, pp_thunk_sndConvertTicks, 'g' };
