/*
 * inpGetPanning — MusyX input layer: returns a voice's panning input
 * (default controller 10), evaluated through synth_input_eval.
 *
 * ROM: 0x80021448 (32 bytes)
 */
#include "native/types.h"
#include "musyx.h"


u16 inpGetPanning(VoiceState *voice)
{
    return (u16)synth_input_eval(voice, &voice->input[1]);
}
