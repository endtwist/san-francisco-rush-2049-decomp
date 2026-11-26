/*
 * inpGetReverb — MusyX input layer: returns a voice's reverb (aux send)
 * input (default controller 91), evaluated through synth_input_eval.
 *
 * ROM: 0x80021528 (32 bytes)
 */
#include "native/types.h"
#include "musyx.h"


u16 inpGetReverb(VoiceState *voice)
{
    return (u16)synth_input_eval(voice, &voice->input[8]);
}
