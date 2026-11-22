/*
 * inpGetDoppler — MusyX input layer: returns a voice's doppler input
 * (default controller 132), evaluated through synth_input_eval(); used as a
 * pitch scale.
 *
 * ROM: 0x800214A8 (32 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#include "musyx_native.h"

u16 pp_synth_input_eval(VoiceState *voice, const ControlInput *input);
u16 pp_inpGetDoppler(VoiceState *voice);

u16 pp_inpGetDoppler(VoiceState *voice)
{
    return (u16)pp_synth_input_eval(voice, &voice->input[4]);
}

PPRet pp_thunk_inpGetDoppler(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_inpGetDoppler((VoiceState *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_inpGetDoppler = { "inpGetDoppler", 0x800214A8u, "i", 'i', 16, pp_thunk_inpGetDoppler, 'g' };
