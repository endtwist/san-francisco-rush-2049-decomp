/*
 * inpGetVolume — MusyX input layer: returns a voice's volume input (default
 * controller 7), evaluated through synth_input_eval.
 *
 * ROM: 0x80021428 (32 bytes)
 */
#include "native/types.h"
#include "musyx.h"


u16 pp_inpGetVolume(VoiceState *voice)
{
    return (u16)pp_synth_input_eval(voice, &voice->input[0]);
}
