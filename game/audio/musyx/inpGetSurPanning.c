/*
 * inpGetSurPanning — MusyX input layer: returns a voice's surround panning
 * input (default controller 131), evaluated through synth_input_eval().
 *
 * ROM: 0x80021468 (32 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"

u16 pp_inpGetSurPanning(u32 voice);

u16 pp_inpGetSurPanning(u32 voice)
{
    {
        return (u16)synth_input_eval(voice, voice + 232 * 1u);
    }
}

PPRet pp_thunk_inpGetSurPanning(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_inpGetSurPanning(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_inpGetSurPanning = { "inpGetSurPanning", 0x80021468u, "i", 'i', 16, pp_thunk_inpGetSurPanning, 'g' };
