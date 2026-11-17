/*
 * inpGetModulation — MusyX input layer: returns a voice's modulation wheel
 * input (default controller 1), evaluated through synth_input_eval().
 *
 * ROM: 0x800214C8 (32 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"

u16 pp_inpGetModulation(u32 voice);

u16 pp_inpGetModulation(u32 voice)
{
    {
        return (u16)synth_input_eval(voice, voice + 286 * 1u);
    }
}

PPRet pp_thunk_inpGetModulation(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_inpGetModulation(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_inpGetModulation = { "inpGetModulation", 0x800214C8u, "i", 'i', 16, pp_thunk_inpGetModulation, 'g' };
