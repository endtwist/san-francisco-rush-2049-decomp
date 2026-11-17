/*
 * inpGetPitchBend — MusyX input layer: returns a voice's pitch wheel input
 * (default controller 128), evaluated through synth_input_eval().
 *
 * ROM: 0x80021488 (32 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"

u16 pp_inpGetPitchBend(u32 voice);

u16 pp_inpGetPitchBend(u32 voice)
{
    {
        return (u16)synth_input_eval(voice, voice + 250 * 1u);
    }
}

PPRet pp_thunk_inpGetPitchBend(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_inpGetPitchBend(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_inpGetPitchBend = { "inpGetPitchBend", 0x80021488u, "i", 'i', 16, pp_thunk_inpGetPitchBend, 'g' };
