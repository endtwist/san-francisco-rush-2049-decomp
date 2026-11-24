/*
 * inpGetPitchBend — MusyX input layer: returns a voice's pitch wheel input
 * (default controller 128), evaluated through synth_input_eval.
 *
 * ROM: 0x80021488 (32 bytes)
 */
#include "native/types.h"
#include "musyx.h"


u16 pp_inpGetPitchBend(VoiceState *voice)
{
    return (u16)pp_synth_input_eval(voice, &voice->input[3]);
}
