/*
 * inpInit — MusyX input layer: gives a voice its default input definitions.
 *
 * Sets the nine 18-byte input definitions (from offset 196) to one source
 * each at scale 256: controllers 7 (volume), 10 (pan), 131 (surround pan),
 * 128 (pitch wheel), 132 (doppler), 1 (modulation), 64 (pedal), 65
 * (portamento) and 91 (reverb), in that slot order.
 *
 * ROM: 0x8002106C (228 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"

void pp_inpInit(VoiceState *voice);

void pp_inpInit(VoiceState *voice)
{
    voice->input[0].source[0].controller = 7;
    voice->input[0].source[0].combine = 0;
    voice->input[0].source[0].scale = 256;
    voice->input[0].count = 1;
    voice->input[1].source[0].controller = 10;
    voice->input[1].source[0].combine = 0;
    voice->input[1].source[0].scale = 256;
    voice->input[1].count = 1;
    voice->input[2].source[0].controller = 131;
    voice->input[2].source[0].combine = 0;
    voice->input[2].source[0].scale = 256;
    voice->input[2].count = 1;
    voice->input[3].source[0].controller = 128;
    voice->input[3].source[0].combine = 0;
    voice->input[3].source[0].scale = 256;
    voice->input[3].count = 1;
    voice->input[5].source[0].controller = 1;
    voice->input[5].source[0].combine = 0;
    voice->input[5].source[0].scale = 256;
    voice->input[5].count = 1;
    voice->input[6].source[0].controller = 64;
    voice->input[6].source[0].combine = 0;
    voice->input[6].source[0].scale = 256;
    voice->input[6].count = 1;
    voice->input[7].source[0].controller = 65;
    voice->input[7].source[0].combine = 0;
    voice->input[7].source[0].scale = 256;
    voice->input[7].count = 1;
    voice->input[8].source[0].controller = 91;
    voice->input[8].source[0].combine = 0;
    voice->input[8].source[0].scale = 256;
    voice->input[8].count = 1;
    voice->input[4].source[0].controller = 132;
    voice->input[4].source[0].combine = 0;
    voice->input[4].source[0].scale = 256;
    voice->input[4].count = 1;
}

PPRet pp_thunk_inpInit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_inpInit((VoiceState *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_inpInit = { "inpInit", 0x8002106Cu, "i", 'v', 32, pp_thunk_inpInit, 'g' };
