/*
 * sndConvertTicks — MusyX: converts the tick count stored at `value` in
 * place into a 24.8 time, using the tick rate of voice state `state`
 * (synthGetTicksPerSecond()).
 *
 * ROM: 0x8001E940 (96 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
#include "musyx_native.h"
u32 pp_synthGetTicksPerSecond(VoiceState *state);

void pp_sndConvertTicks(u32 *value, VoiceState *state);

void pp_sndConvertTicks(u32 *value, VoiceState *state)
{
    u32 rate;
    rate = pp_synthGetTicksPerSecond(state);
    *value = (pp_div_u32(*value << 16, rate) * 1000u) >> 5;
}

PPRet pp_thunk_sndConvertTicks(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_sndConvertTicks((u32 *)nat_ptr(a[0].v.i), (VoiceState *)nat_ptr(a[1].v.i));
    return r;
}
const PPPortInfo pp_info_sndConvertTicks = { "sndConvertTicks", 0x8001E940u, "ii", 'v', 32, pp_thunk_sndConvertTicks, 'g' };
