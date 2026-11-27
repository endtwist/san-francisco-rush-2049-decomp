/*
 * inpGetPedal — MusyX input layer: returns a voice's sustain pedal input
 * (default controller 64), evaluated through synth_input_eval.
 *
 * ROM: 0x800214E8 (32 bytes)
 */
#include "native/types.h"
#include "musyx.h"


u16 inpGetPedal(VoiceState *voice)
{
    return (u16)synth_input_eval(voice, &voice->input[6]);
}
