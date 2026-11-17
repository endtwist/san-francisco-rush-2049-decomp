/*
 * inpGetPedal — MusyX input layer: returns a voice's sustain pedal input
 * (default controller 64), evaluated through synth_input_eval().
 *
 * ROM: 0x800214E8 (32 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"

u16 pp_inpGetPedal(u32 voice);

u16 pp_inpGetPedal(u32 voice)
{
    {
        return (u16)synth_input_eval(voice, voice + 304 * 1u);
    }
}

PPRet pp_thunk_inpGetPedal(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_inpGetPedal(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_inpGetPedal = { "inpGetPedal", 0x800214E8u, "i", 'i', 16, pp_thunk_inpGetPedal, 'g' };
