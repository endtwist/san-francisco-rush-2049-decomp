/*
 * inpGetPedal — MusyX input layer: returns a voice's sustain pedal input
 * (default controller 64), evaluated through synth_input_eval().
 *
 * ROM: 0x800214E8 (32 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#include "musyx_native.h"

u16 pp_synth_input_eval(VoiceState *voice, const ControlInput *input);
u16 pp_inpGetPedal(VoiceState *voice);

u16 pp_inpGetPedal(VoiceState *voice)
{
    return (u16)pp_synth_input_eval(voice, &voice->input[6]);
}

PPRet pp_thunk_inpGetPedal(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_inpGetPedal((VoiceState *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_inpGetPedal = { "inpGetPedal", 0x800214E8u, "i", 'i', 16, pp_thunk_inpGetPedal, 'g' };
