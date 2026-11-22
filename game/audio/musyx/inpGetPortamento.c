/*
 * inpGetPortamento — MusyX input layer: returns a voice's portamento switch
 * input (default controller 65), evaluated through synth_input_eval().
 *
 * ROM: 0x80021508 (32 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#include "musyx_native.h"

u16 pp_synth_input_eval(VoiceState *voice, const ControlInput *input);
u16 pp_inpGetPortamento(VoiceState *voice);

u16 pp_inpGetPortamento(VoiceState *voice)
{
    return (u16)pp_synth_input_eval(voice, &voice->input[7]);
}

PPRet pp_thunk_inpGetPortamento(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_inpGetPortamento((VoiceState *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_inpGetPortamento = { "inpGetPortamento", 0x80021508u, "i", 'i', 16, pp_thunk_inpGetPortamento, 'g' };
