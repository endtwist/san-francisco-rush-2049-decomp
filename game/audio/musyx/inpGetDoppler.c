/*
 * inpGetDoppler — MusyX input layer: returns a voice's doppler input
 * (default controller 132), evaluated through synth_input_eval(); used as a
 * pitch scale.
 *
 * ROM: 0x800214A8 (32 bytes)
 */
#include "pp_rt.h"

u16 pp_inpGetDoppler(u32 voice);

u16 pp_inpGetDoppler(u32 voice)
{
    {
        return (u16)pp_call_i(0x80021150u, "ii", "synth_input_eval", 2, pp_ai(voice), pp_ai(voice + 268 * 1u));
    }
}

PPRet pp_thunk_inpGetDoppler(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_inpGetDoppler(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_inpGetDoppler = { "inpGetDoppler", 0x800214A8u, "i", 'i', 16, pp_thunk_inpGetDoppler, 'g' };
