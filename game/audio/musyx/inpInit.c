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
    voice->input0_controller = 7;
    voice->input0_combine = 0;
    voice->input0_scale = 256;
    voice->input0_count = 1;
    voice->input1_controller = 10;
    voice->input1_combine = 0;
    voice->input1_scale = 256;
    voice->input1_count = 1;
    voice->input2_controller = 131;
    voice->input2_combine = 0;
    voice->input2_scale = 256;
    voice->input2_count = 1;
    voice->input3_controller = 128;
    voice->input3_combine = 0;
    voice->input3_scale = 256;
    voice->input3_count = 1;
    voice->input5_controller = 1;
    voice->input5_combine = 0;
    voice->input5_scale = 256;
    voice->input5_count = 1;
    voice->input6_controller = 64;
    voice->input6_combine = 0;
    voice->input6_scale = 256;
    voice->input6_count = 1;
    voice->input7_controller = 65;
    voice->input7_combine = 0;
    voice->input7_scale = 256;
    voice->input7_count = 1;
    voice->input8_controller = 91;
    voice->input8_combine = 0;
    voice->input8_scale = 256;
    voice->input8_count = 1;
    voice->input4_controller = 132;
    voice->input4_combine = 0;
    voice->input4_scale = 256;
    voice->input4_count = 1;
}

PPRet pp_thunk_inpInit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_inpInit((VoiceState *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_inpInit = { "inpInit", 0x8002106Cu, "i", 'v', 32, pp_thunk_inpInit, 'g' };
