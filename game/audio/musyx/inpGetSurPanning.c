/*
 * inpGetSurPanning — MusyX input layer: returns a voice's surround panning
 * input (default controller 131), evaluated through synth_input_eval.
 *
 * ROM: 0x80021468 (32 bytes)
 */
#include "native/types.h"
#include "musyx.h"


u16 pp_inpGetSurPanning(VoiceState *voice)
{
    return (u16)pp_synth_input_eval(voice, &voice->input[2]);
}
