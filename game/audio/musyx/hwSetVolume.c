/*
 * hwSetVolume — MusyX hardware layer: sets a voice's mix gains.
 *
 * Passes volume, pan, span and the auxiliary send to hw_volume_calc, which
 * writes the four gain fields (gain_right to gain_aux) of the voice record.
 *
 * ROM: 0x80014A74 (124 bytes)
 */
#include "native/types.h"
#include "musyx_native.h"
#include "musyx.h"


void pp_hwSetVolume(s32 index, u32 volume, u32 pan, u32 span, u32 aux)
{
    AudioState *voice = MX_VOICE(index);
    pp_hw_volume_calc(&voice->gain_left, &voice->gain_right, volume, pan, span, &voice->gain_span, aux, &voice->gain_aux);
}
