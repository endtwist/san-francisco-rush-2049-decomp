/*
 * inpGetReverb — MusyX input layer: returns a voice's reverb (aux send)
 * input (default controller 91), evaluated through synth_input_eval().
 *
 * ROM: 0x80021528 (32 bytes)
 */
#include "pp_rt.h"

u16 pp_inpGetReverb(u32 voice);

u16 pp_inpGetReverb(u32 voice)
{
    {
        return (u16)pp_call_i(0x80021150u, "ii", "synth_input_eval", 2, pp_ai(voice), pp_ai(voice + 340 * 1u));
    }
}

PPRet pp_thunk_inpGetReverb(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_inpGetReverb(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_inpGetReverb = { "inpGetReverb", 0x80021528u, "i", 'i', 16, pp_thunk_inpGetReverb, 'g' };
