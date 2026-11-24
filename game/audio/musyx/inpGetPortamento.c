/*
 * inpGetPortamento — MusyX input layer: returns a voice's portamento switch
 * input (default controller 65), evaluated through synth_input_eval.
 *
 * ROM: 0x80021508 (32 bytes)
 */
#include "native/types.h"
#include "musyx.h"


u16 pp_inpGetPortamento(VoiceState *voice)
{
    return (u16)pp_synth_input_eval(voice, &voice->input[7]);
}
