/*
 * inpGetPanning — MusyX input layer: returns a voice's panning input
 * (default controller 10), evaluated through synth_input_eval().
 *
 * ROM: 0x80021448 (32 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"

u16 pp_inpGetPanning(u32 voice);

u16 pp_inpGetPanning(u32 voice)
{
    {
        return (u16)synth_input_eval(voice, voice + 214 * 1u);
    }
}

PPRet pp_thunk_inpGetPanning(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_inpGetPanning(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_inpGetPanning = { "inpGetPanning", 0x80021448u, "i", 'i', 16, pp_thunk_inpGetPanning, 'g' };
