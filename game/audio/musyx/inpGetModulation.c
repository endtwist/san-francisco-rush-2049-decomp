/*
 * inpGetModulation — MusyX input layer: returns a voice's modulation wheel
 * input (default controller 1), evaluated through synth_input_eval.
 *
 * ROM: 0x800214C8 (32 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"

u16 pp_synth_input_eval(VoiceState *voice, const ControlInput *input);
u16 pp_inpGetModulation(VoiceState *voice);

u16 pp_inpGetModulation(VoiceState *voice)
{
    return (u16)pp_synth_input_eval(voice, &voice->input[5]);
}
