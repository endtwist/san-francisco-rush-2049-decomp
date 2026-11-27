/*
 * inpGetModulation — MusyX input layer: returns a voice's modulation wheel
 * input (default controller 1), evaluated through synth_input_eval.
 *
 * ROM: 0x800214C8 (32 bytes)
 */
#include "native/types.h"
#include "musyx.h"


u16 inpGetModulation(VoiceState *voice)
{
    return (u16)synth_input_eval(voice, &voice->input[5]);
}
