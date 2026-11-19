/*
 * inpGetModulation — MusyX input layer: returns a voice's modulation wheel
 * input (default controller 1), evaluated through synth_input_eval().
 *
 * ROM: 0x800214C8 (32 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#include "musyx_native.h"

u16 pp_inpGetModulation(VoiceState *voice);

u16 pp_inpGetModulation(VoiceState *voice)
{
    return (u16)synth_input_eval(MX_ADDR(voice), MX_INPUT_ADDR(voice, 5));
}

PPRet pp_thunk_inpGetModulation(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_inpGetModulation((VoiceState *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_inpGetModulation = { "inpGetModulation", 0x800214C8u, "i", 'i', 16, pp_thunk_inpGetModulation, 'g' };
