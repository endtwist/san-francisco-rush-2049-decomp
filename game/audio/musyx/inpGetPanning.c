/*
 * inpGetPanning — MusyX input layer: returns a voice's panning input
 * (default controller 10), evaluated through synth_input_eval.
 *
 * ROM: 0x80021448 (32 bytes)
 */
#include "native/types.h"

u16 pp_synth_input_eval(VoiceState *voice, const ControlInput *input);
u16 pp_inpGetPanning(VoiceState *voice);

u16 pp_inpGetPanning(VoiceState *voice)
{
    return (u16)pp_synth_input_eval(voice, &voice->input[1]);
}
