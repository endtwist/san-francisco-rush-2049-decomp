/*
 * inpGetSurPanning — MusyX input layer: returns a voice's surround panning
 * input (default controller 131), evaluated through synth_input_eval().
 *
 * ROM: 0x80021468 (32 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#include "musyx_native.h"

u16 pp_inpGetSurPanning(VoiceState *voice);

u16 pp_inpGetSurPanning(VoiceState *voice)
{
    return (u16)synth_input_eval(MX_ADDR(voice), MX_INPUT_ADDR(voice, 2));
}

PPRet pp_thunk_inpGetSurPanning(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_inpGetSurPanning((VoiceState *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_inpGetSurPanning = { "inpGetSurPanning", 0x80021468u, "i", 'i', 16, pp_thunk_inpGetSurPanning, 'g' };
