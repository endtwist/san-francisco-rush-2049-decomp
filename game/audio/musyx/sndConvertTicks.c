/*
 * sndConvertTicks — MusyX: converts the tick count stored at `value` in
 * place into a 24.8 time, using the tick rate of voice state `state`
 * (synthGetTicksPerSecond).
 *
 * ROM: 0x8001E940 (96 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"
u32 pp_synthGetTicksPerSecond(VoiceState *state);

void pp_sndConvertTicks(u32 *value, VoiceState *state);

void pp_sndConvertTicks(u32 *value, VoiceState *state)
{
    u32 rate;
    rate = pp_synthGetTicksPerSecond(state);
    *value = (pp_div_u32(*value << 16, rate) * 1000u) >> 5;
}
