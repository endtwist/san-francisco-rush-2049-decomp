/*
 * inpGetPortamento — MusyX input layer: returns a voice's portamento switch
 * input (default controller 65), evaluated through synth_input_eval().
 *
 * ROM: 0x80021508 (32 bytes)
 */
#include "pp_rt.h"

u16 pp_inpGetPortamento(u32 voice);

u16 pp_inpGetPortamento(u32 voice)
{
    {
        return (u16)pp_call_i(0x80021150u, "ii", "synth_input_eval", 2, pp_ai(voice), pp_ai(voice + 322 * 1u));
    }
}

PPRet pp_thunk_inpGetPortamento(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_inpGetPortamento(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_inpGetPortamento = { "inpGetPortamento", 0x80021508u, "i", 'i', 16, pp_thunk_inpGetPortamento, 'g' };
